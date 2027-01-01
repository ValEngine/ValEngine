#include "app/file_picker.h"
#include "app/window.h"
#include <chrono>
#include <shobjidl.h>
#include <wrl/client.h>

static std::filesystem::path askVideo(HWND owner) {
    std::filesystem::path chosen;
    if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED))) return chosen;
    {
        Microsoft::WRL::ComPtr<IFileOpenDialog> dialog;
        Microsoft::WRL::ComPtr<IShellItem> item;
        const COMDLG_FILTERSPEC types[] = {{L"Videos", L"*.mp4;*.m4v;*.mov;*.mkv;*.webm;*.avi;*.wmv"}, {L"All files", L"*.*"}};
        PWSTR name = nullptr;
        if (SUCCEEDED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dialog)))
            && SUCCEEDED(dialog->SetFileTypes(2, types)) && SUCCEEDED(dialog->SetTitle(L"Choose the video of the song"))
            && SUCCEEDED(dialog->Show(owner)) && SUCCEEDED(dialog->GetResult(&item))
            && SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &name))) {
            chosen = name;
            CoTaskMemFree(name);
        }
    }
    CoUninitialize();
    return chosen;
}

void FilePicker::open(HWND owner) {
    if (!ui.unattended && !choice_.valid()) choice_ = std::async(std::launch::async, askVideo, owner);
}

std::filesystem::path FilePicker::poll() {
    if (!choice_.valid() || choice_.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return {};
    return choice_.get();
}
