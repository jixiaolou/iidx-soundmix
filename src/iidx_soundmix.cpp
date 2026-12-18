// SPDX-License-Identifier: GPL-3.0-only
#include "plugin.h"

#include <spicesdk.h>

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <filesystem>
#include <string>
#include <vector>

namespace {

HMODULE g_module = nullptr;

void __cdecl OnDestroy() {
    // The plugin owns no persistent threads or objects that need teardown.
}

std::wstring ModuleDirectory(HMODULE module) {
    std::vector<wchar_t> buffer(32768, L'\0');
    const DWORD length = GetModuleFileNameW(module, buffer.data(), static_cast<DWORD>(buffer.size()));
    if (length == 0 || length >= buffer.size()) return {};
    return std::filesystem::path(std::wstring(buffer.data(), length)).parent_path().wstring();
}

} // namespace

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_module = instance;
        DisableThreadLibraryCalls(instance);
    }
    return TRUE;
}

SPICE_SDK_ENTRY_POINT spice_sdk_entry_point(spice_sdk_init_func* init) {
    const std::wstring root = ModuleDirectory(g_module);
    if (root.empty()) return 0;
    if (!init) return iidx_soundmix::RunPlugin(root, nullptr, L"Spice SDK entry was called without an init function");

    SPICE_SDK_V0 sdk{};
    sdk.size = sizeof(sdk);
    const SPICE_SDK_STATUS_CODE status = init(0, OnDestroy, &sdk);
    if (status != SPICE_SDK_STATUS_SUCCESS) {
        return iidx_soundmix::RunPlugin(root, nullptr, L"Spice SDK init failed with status " + std::to_wstring(status));
    }
    if (!sdk.log) return iidx_soundmix::RunPlugin(root, nullptr, L"Spice SDK did not provide a log function");
    return iidx_soundmix::RunPlugin(root, sdk.log, L"");
}
