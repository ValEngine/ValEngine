#include "update/package.h"
#include <windows.h>
#include <bcrypt.h>
#include <algorithm>
#include <cctype>
#include <fstream>
#include <map>
#include <sstream>
#include <vector>

namespace update {

std::optional<Version> readVersion(const std::string& text) {
    Version v{};
    std::istringstream all(text);
    std::string part;
    size_t n = 0;
    for (; std::getline(all, part, '.'); n++) {
        if (n == 4 || part.empty() || part.size() > 9 || !std::all_of(part.begin(), part.end(), [](unsigned char c) { return std::isdigit(c); })) return {};
        v[n] = std::stoi(part);
    }
    if (n != 4 || text.back() == '.') return {};
    return v;
}

std::string shortVersion(const Version& v) {
    char b[48];
    std::snprintf(b, sizeof b, "%d.%02d.%02d", v[0], v[1], v[2]);
    return b;
}

std::optional<Offer> readOffer(const std::string& text) {
    constexpr uint64_t kMost = 1ull << 30;
    std::map<std::string, std::vector<std::string>> lines;
    std::istringstream all(text);
    for (std::string line; std::getline(all, line);) {
        std::istringstream words(line);
        std::string key;
        if (!(words >> key)) continue;
        for (std::string w; words >> w;) lines[key].push_back(w);
    }
    const auto safe = [](const std::string& s, const char* also) {
        return !s.empty() && s.size() <= 100 && s[0] != '.' && std::all_of(s.begin(), s.end(), [&](unsigned char c) { return std::isalnum(c) || std::string(also).find(char(c)) != std::string::npos; });
    };
    const auto package = [&](const char* key) -> std::optional<Package> {
        const auto& w = lines[key];
        if (w.size() != 3 || !safe(w[0], "._-") || w[1].size() > 12 || !std::all_of(w[1].begin(), w[1].end(), [](unsigned char c) { return std::isdigit(c); })) return {};
        if (w[2].size() != 64 || w[2].find_first_not_of("0123456789abcdef") != std::string::npos) return {};
        const Package p{w[0], w[2], std::stoull(w[1])};
        return p.size == 0 || p.size > kMost ? std::nullopt : std::optional(p);
    };
    if (lines["ValEngine-update"] != std::vector<std::string>{"1"} || lines["version"].size() != 1 || lines["runtime"].size() != 1 || !safe(lines["runtime"][0], "")) return {};
    const auto version = readVersion(lines["version"][0]);
    const auto programs = package("programs"), whole = package("whole");
    if (!version || !programs || !whole) return {};
    return Offer{*version, lines["version"][0], lines["runtime"][0], *programs, *whole};
}

std::string sha256Of(const std::filesystem::path& file) {
    std::ifstream in(file, std::ios::binary);
    BCRYPT_ALG_HANDLE algorithm = nullptr;
    BCRYPT_HASH_HANDLE hash = nullptr;
    if (!in || BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, nullptr, 0) < 0) return {};
    std::string r;
    unsigned char out[32];
    if (BCryptCreateHash(algorithm, &hash, nullptr, 0, nullptr, 0, 0) >= 0) {
        std::vector<char> part(1 << 20);
        bool good = true;
        while (good && (in.read(part.data(), std::streamsize(part.size())), in.gcount() > 0))
            good = BCryptHashData(hash, reinterpret_cast<unsigned char*>(part.data()), ULONG(in.gcount()), 0) >= 0;
        if (good && !in.bad() && BCryptFinishHash(hash, out, sizeof out, 0) >= 0)
            for (const unsigned char c : out) {
                r += "0123456789abcdef"[c >> 4];
                r += "0123456789abcdef"[c & 15];
            }
        BCryptDestroyHash(hash);
    }
    BCryptCloseAlgorithmProvider(algorithm, 0);
    return r;
}

std::optional<std::string> placeOf(const std::string& entry) {
    // nothing that Windows could take for another place: only plain names, one inside the other
    std::vector<std::string> names{""};
    for (const char c : entry) {
        if (c == '/') names.emplace_back();
        else if (c < 32 || c > 126 || std::string("\\:*?\"<>|").find(c) != std::string::npos) return {};
        else names.back() += c;
    }
    const bool isFolder = names.back().empty() && names.size() > 1;
    if (isFolder) names.pop_back();
    static constexpr const char* kDevices[]{"con", "prn", "aux", "nul", "com", "lpt"};
    std::vector<std::string> low;
    for (const std::string& n : names) {
        if (n.empty() || n.back() == '.' || n.back() == ' ' || n.front() == ' ') return {};  // "." and ".." too
        std::string l = n;
        for (char& c : l) c = char(std::tolower(static_cast<unsigned char>(c)));
        const std::string stem = l.substr(0, l.find('.'));
        for (const std::string device : kDevices)
            if (stem == device || (device.size() == 3 && stem.size() == 4 && (device == "com" || device == "lpt") && stem.starts_with(device) && std::isdigit(static_cast<unsigned char>(stem[3])))) return {};
        low.push_back(l);
    }
    if (low[0] != "valengine") return {};
    if (isFolder || low.size() < 2) return "";
    const auto rest = [&](size_t from) {
        std::string r;
        for (size_t k = from; k < names.size(); k++) r += "/" + names[k];
        return r;
    };
    if (low[1] == "play" && low.size() > 2) {
        // of the person, or of the update itself
        if (low[2] == "settings.ini" || low[2] == "next" || low[2] == "update" || low[2] == "previous" || low[2] == "staging") return {};
        return "app" + rest(2);
    }
    static constexpr const char* kBeside[]{"valengine.exe", "readme.md", "license", "third_party.md", ".env.example"};
    const bool goes = low[1] == "licenses" ? low.size() > 2 : low.size() == 2 && std::find(std::begin(kBeside), std::end(kBeside), low[1]) != std::end(kBeside);
    return goes ? "root" + rest(1) : "";
}

}
