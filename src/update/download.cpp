#include "update/download.h"
#include <windows.h>
#include <winhttp.h>
#include <fstream>
#include <memory>
#include <vector>

namespace update {

namespace {
    struct Close { void operator()(void* h) const { WinHttpCloseHandle(h); } };
    using Handle = std::unique_ptr<void, Close>;
}

bool download(const Source& source, const std::string& path, uint64_t most, const std::filesystem::path& to, const std::atomic<bool>& cancel,
    const std::function<void(uint64_t)>& progress) {
    const std::string whole = source.url + path;
    const std::wstring url(whole.begin(), whole.end());
    URL_COMPONENTS parts{};
    parts.dwStructSize = sizeof parts;
    parts.dwHostNameLength = parts.dwUrlPathLength = DWORD(-1);
    if (!WinHttpCrackUrl(url.c_str(), 0, 0, &parts)) return false;
    const std::wstring host(parts.lpszHostName, parts.dwHostNameLength), file(parts.lpszUrlPath, parts.dwUrlPathLength);
    const bool secure = parts.nScheme == INTERNET_SCHEME_HTTPS;
    if (!secure && !(source.isLocalTest && host == L"127.0.0.1")) return false;

    const Handle session(WinHttpOpen(L"ValEngine", source.isLocalTest ? WINHTTP_ACCESS_TYPE_NO_PROXY : WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, nullptr, nullptr, 0));
    if (!session || !WinHttpSetTimeouts(session.get(), 10000, 10000, 10000, 10000)) return false;
    const Handle server(WinHttpConnect(session.get(), host.c_str(), parts.nPort, 0));
    if (!server) return false;
    const Handle request(WinHttpOpenRequest(server.get(), L"GET", file.c_str(), nullptr, nullptr, nullptr, secure ? WINHTTP_FLAG_SECURE : 0));
    if (!request) return false;
    // GitHub sends the file from another address, which has to be HTTPS too
    DWORD redirects = WINHTTP_OPTION_REDIRECT_POLICY_DISALLOW_HTTPS_TO_HTTP, without = WINHTTP_DISABLE_COOKIES | WINHTTP_DISABLE_AUTHENTICATION;
    if (!WinHttpSetOption(request.get(), WINHTTP_OPTION_REDIRECT_POLICY, &redirects, sizeof redirects)
        || !WinHttpSetOption(request.get(), WINHTTP_OPTION_DISABLE_FEATURE, &without, sizeof without)) return false;
    if (!WinHttpSendRequest(request.get(), nullptr, 0, nullptr, 0, 0, 0) || !WinHttpReceiveResponse(request.get(), nullptr)) return false;
    DWORD status = 0, size = sizeof status;
    if (!WinHttpQueryHeaders(request.get(), WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &status, &size, nullptr) || status != 200) return false;

    std::ofstream out(to, std::ios::binary | std::ios::trunc);
    std::vector<char> part(1 << 16);
    uint64_t all = 0;
    while (out && !cancel) {
        DWORD got = 0;
        if (!WinHttpReadData(request.get(), part.data(), DWORD(part.size()), &got)) return false;
        if (!got) {
            out.close();
            return bool(out);
        }
        if ((all += got) > most) return false;
        out.write(part.data(), got);
        progress(all);
    }
    return false;
}

}
