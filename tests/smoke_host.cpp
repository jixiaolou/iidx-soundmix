// SPDX-License-Identifier: GPL-3.0-only
#include <spicesdk.h>

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <cstdio>
#include <string>
#include <vector>

namespace {
std::vector<std::string> g_logs;
SPICE_SDK_STATUS_CODE __cdecl FakeLog(SPICE_SDK_LOG_LEVEL level, const char* module, const char* message) {
    char prefix[8];
    std::snprintf(prefix, sizeof(prefix), "[%d]", static_cast<int>(level));
    g_logs.push_back(std::string(prefix) + " " + (module ? module : "") + ": " + (message ? message : ""));
    return SPICE_SDK_STATUS_SUCCESS;
}
SPICE_SDK_STATUS_CODE __cdecl FakeInit(std::uint32_t version, spice_sdk_destroy_callback_func*, void* functions) {
    if (version != 0 || !functions) return SPICE_SDK_STATUS_INVALID_ARGUMENT_1;
    auto* sdk = static_cast<SPICE_SDK_V0*>(functions);
    sdk->log = &FakeLog;
    return SPICE_SDK_STATUS_SUCCESS;
}
} // namespace

int wmain(int argc, wchar_t** argv) {
    if (argc != 2) { std::fwprintf(stderr, L"usage: smoke_host <fixture-dll>\n"); return 2; }
    HMODULE module = LoadLibraryW(argv[1]);
    if (!module) { std::fwprintf(stderr, L"LoadLibraryW failed: %lu\n", GetLastError()); return 2; }
    using Entry = int (__cdecl *)(spice_sdk_init_func*);
    Entry entry = reinterpret_cast<Entry>(GetProcAddress(module, "spice_sdk_entry_point"));
    if (!entry) { std::fwprintf(stderr, L"GetProcAddress failed\n"); FreeLibrary(module); return 2; }
    const int result = entry(&FakeInit);
    FreeLibrary(module);
    for (const auto& line : g_logs) std::printf("SDKLOG %s\n", line.c_str());
    std::printf("ENTRYRETURN=%d\n", result);
    return result == 1 ? 0 : 1;
}
