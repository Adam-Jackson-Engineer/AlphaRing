#define RC_WINHTTP_PRIVATE_IMPL
#include "WinHttpPrivate.h"

#include <mutex>

namespace RingChief::WinHttpPrivate {

    namespace {
        std::wstring FolderOfThisDll() {
            HMODULE self = nullptr;
            wchar_t path[MAX_PATH] = {0};
            if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                    reinterpret_cast<LPCWSTR>(&FolderOfThisDll), &self) ||
                !GetModuleFileNameW(self, path, MAX_PATH)) return L"";
            std::wstring p = path;
            return p.substr(0, p.find_last_of(L"\\/") + 1);
        }

        // Copy System32\winhttp.dll to <folder>\rc_winhttp_<size>_<time>.dll (named after the
        // system file, so a Windows update makes a fresh copy) and load it.
        HMODULE LoadCopy(const std::wstring& folder, const std::wstring& source, const WIN32_FILE_ATTRIBUTE_DATA& info,
                         std::wstring& used) {
            if (folder.empty()) return nullptr;
            CreateDirectoryW(folder.c_str(), nullptr);
            wchar_t name[96];
            swprintf_s(name, L"rc_winhttp_%lu_%08lx.dll", info.nFileSizeLow, info.ftLastWriteTime.dwLowDateTime);
            std::wstring target = folder + name;
            WIN32_FILE_ATTRIBUTE_DATA have{};
            bool present = GetFileAttributesExW(target.c_str(), GetFileExInfoStandard, &have) &&
                           have.nFileSizeLow == info.nFileSizeLow && have.nFileSizeHigh == info.nFileSizeHigh;
            if (!present && !CopyFileW(source.c_str(), target.c_str(), FALSE)) return nullptr;
            HMODULE m = LoadLibraryExW(target.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
            if (m) used = target;
            return m;
        }

        Api Load() {
            Api api;   // defaults: the normal winhttp.dll functions
            wchar_t off[8] = {0};
            if (GetEnvironmentVariableW(L"RINGCHIEF_SHARED_WINHTTP", off, 8) && off[0] == L'1') { api.path = L"(RINGCHIEF_SHARED_WINHTTP=1)"; return api; }
            wchar_t system[MAX_PATH] = {0};
            if (!GetSystemDirectoryW(system, MAX_PATH)) { api.path = L"(no system folder)"; return api; }
            std::wstring source = std::wstring(system) + L"\\winhttp.dll";
            WIN32_FILE_ATTRIBUTE_DATA info{};
            if (!GetFileAttributesExW(source.c_str(), GetFileExInfoStandard, &info)) { api.path = L"(no winhttp.dll)"; return api; }

            std::wstring used;
            HMODULE m = LoadCopy(FolderOfThisDll() + L"alpha_ring\\", source, info, used);
            if (!m) {
                wchar_t temp[MAX_PATH] = {0};
                if (GetTempPathW(MAX_PATH, temp)) m = LoadCopy(std::wstring(temp) + L"RingChief\\", source, info, used);
            }
            if (!m) { api.path = L"(copy failed; using the shared winhttp.dll)"; return api; }

            Api priv;
            bool ok = true;
#define RC_WINHTTP_RESOLVE(fn) \
            if (auto p = reinterpret_cast<decltype(&::fn)>(GetProcAddress(m, #fn))) priv.fn = p; else ok = false;
            RC_WINHTTP_FUNCS(RC_WINHTTP_RESOLVE)
#undef RC_WINHTTP_RESOLVE
            if (!ok) { FreeLibrary(m); api.path = L"(copy incomplete; using the shared winhttp.dll)"; return api; }
            priv.is_private = true;
            priv.path = used;
            return priv;
        }
    }

    const Api& Get() {
        static Api api;
        static std::once_flag once;
        std::call_once(once, [] { api = Load(); });
        return api;
    }

}  // namespace RingChief::WinHttpPrivate
