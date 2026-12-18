// SPDX-License-Identifier: GPL-3.0-only
#include "plugin.h"
#include "ini_config.h"
#include "sd9_gain.h"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <algorithm>
#include <cstdint>
#include <cwctype>
#include <filesystem>
#include <fstream>
#include <map>
#include <string_view>
#include <system_error>
#include <vector>

namespace iidx_soundmix {
namespace {

namespace fs = std::filesystem;

constexpr wchar_t kPluginVersion[] = L"0.1.0";
constexpr wchar_t kIniName[] = L"iidx-soundmix.ini";
constexpr wchar_t kLogName[] = L"iidx-soundmix.log";
constexpr wchar_t kModFolderName[] = L"000_iidx-soundmix";
constexpr wchar_t kStateName[] = L"generated-files.txt";

std::string WideToUtf8(const std::wstring& value) {
    if (value.empty()) return {};
    const int needed = WideCharToMultiByte(CP_UTF8, 0, value.data(), static_cast<int>(value.size()), nullptr, 0, nullptr, nullptr);
    if (needed <= 0) return {};
    std::string result(static_cast<std::size_t>(needed), '\0');
    WideCharToMultiByte(CP_UTF8, 0, value.data(), static_cast<int>(value.size()), result.data(), needed, nullptr, nullptr);
    return result;
}

bool Utf8ToWide(const std::string& value, std::wstring& out) {
    out.clear();
    if (value.empty()) return true;
    const int needed = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(), static_cast<int>(value.size()), nullptr, 0);
    if (needed <= 0) return false;
    out.resize(static_cast<std::size_t>(needed));
    return MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(), static_cast<int>(value.size()), out.data(), needed) == needed;
}

class Logger {
public:
    Logger(const fs::path& path, spice_sdk_log_func* sdk) : sdk_(sdk) {
        file_.open(path, std::ios::binary | std::ios::trunc);
    }

    void Info(const std::wstring& message) { Write(SPICE_SDK_LOG_LEVEL_INFO, L"I", message); }
    void Warning(const std::wstring& message) { Write(SPICE_SDK_LOG_LEVEL_WARNING, L"W", message); }
    void Error(const std::wstring& message) { Write(SPICE_SDK_LOG_LEVEL_WARNING, L"E", message); }

private:
    std::ofstream file_;
    spice_sdk_log_func* sdk_ = nullptr;

    void Write(SPICE_SDK_LOG_LEVEL level, const wchar_t* letter, const std::wstring& message) {
        SYSTEMTIME now{};
        GetLocalTime(&now);
        wchar_t stamp[32]{};
        swprintf_s(stamp, L"%04u-%02u-%02u %02u:%02u:%02u.%03u", now.wYear, now.wMonth, now.wDay,
                   now.wHour, now.wMinute, now.wSecond, now.wMilliseconds);
        const std::wstring line = std::wstring(stamp) + L" [" + letter + L"] " + message + L"\n";
        if (file_.is_open()) {
            const std::string utf8 = WideToUtf8(line);
            file_.write(utf8.data(), static_cast<std::streamsize>(utf8.size()));
            file_.flush();
        }
        if (sdk_) {
            const std::string utf8 = WideToUtf8(message);
            sdk_(level, "iidx-soundmix", utf8.c_str());
        }
    }
};

bool ReadAllBytes(const fs::path& path, std::vector<std::uint8_t>& out) {
    out.clear();
    std::ifstream in(path, std::ios::binary | std::ios::ate);
    if (!in.is_open()) return false;
    const std::streampos end = in.tellg();
    if (end <= 0 || end > static_cast<std::streampos>(0x7FFFFFFF)) return false;
    out.resize(static_cast<std::size_t>(end));
    in.seekg(0, std::ios::beg);
    in.read(reinterpret_cast<char*>(out.data()), static_cast<std::streamsize>(out.size()));
    return in.good() && static_cast<std::size_t>(in.gcount()) == out.size();
}

bool IsSafeStateRelativePath(const std::wstring& value) {
    if (value.empty()) return false;
    const fs::path p(value);
    if (p.is_absolute() || p.has_root_name() || p.has_root_directory()) return false;
    for (const auto& component : p) {
        if (component == L".." || component == L"." || component.empty()) return false;
    }
    return true;
}

fs::path StatePath(const fs::path& mod_dir) { return mod_dir / kStateName; }

void CleanupGenerated(Logger& log, const fs::path& mod_dir) {
    const fs::path state = StatePath(mod_dir);
    std::error_code ec;
    if (!fs::is_regular_file(state, ec)) return;
    std::vector<std::uint8_t> raw;
    if (!ReadAllBytes(state, raw)) { log.Warning(L"could not read previous generated-files.txt; stale overrides were not cleaned"); return; }
    std::string text(raw.begin(), raw.end());
    std::size_t start = 0;
    while (start <= text.size()) {
        const std::size_t nl = text.find('\n', start);
        const std::size_t end = nl == std::string::npos ? text.size() : nl;
        std::string line = text.substr(start, end - start);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!line.empty()) {
            std::wstring wide;
            if (!Utf8ToWide(line, wide) || !IsSafeStateRelativePath(wide)) {
                log.Warning(L"ignored an unsafe entry in generated-files.txt");
            } else {
                const fs::path target = (mod_dir / fs::path(wide)).lexically_normal();
                std::error_code remove_ec;
                if (fs::exists(target, remove_ec)) {
                    fs::remove(target, remove_ec);
                    if (remove_ec) log.Warning(L"could not remove stale override " + target.wstring() + L": " + std::to_wstring(remove_ec.value()));
                    else log.Info(L"removed stale override " + target.wstring());
                }
            }
        }
        if (nl == std::string::npos) break;
        start = nl + 1;
    }
    fs::remove(state, ec);
}

bool WriteState(Logger& log, const fs::path& mod_dir, const std::vector<std::wstring>& outputs) {
    const fs::path state = StatePath(mod_dir);
    std::error_code ec;
    if (outputs.empty()) {
        fs::remove(state, ec);
        return !ec;
    }
    const fs::path temp(state.wstring() + L".tmp");
    std::ofstream out(temp, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) { log.Error(L"cannot write state file " + temp.wstring()); return false; }
    for (const auto& rel : outputs) {
        const std::string line = WideToUtf8(rel) + "\n";
        out.write(line.data(), static_cast<std::streamsize>(line.size()));
    }
    out.flush();
    const bool ok = out.good();
    out.close();
    if (!ok || !MoveFileExW(temp.c_str(), state.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        log.Error(L"cannot replace state file " + state.wstring());
        fs::remove(temp, ec);
        return false;
    }
    return true;
}

bool WriteGeneratedFile(const fs::path& target, const std::vector<std::uint8_t>& bytes, std::wstring& error) {
    std::error_code ec;
    fs::create_directories(target.parent_path(), ec);
    if (ec) { error = L"cannot create output directory: " + std::to_wstring(ec.value()); return false; }
    const fs::path temp(target.wstring() + L".tmp");
    fs::remove(temp, ec);
    ec.clear();
    std::ofstream out(temp, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) { error = L"cannot open temporary output"; return false; }
    out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    out.flush();
    const bool ok = out.good();
    out.close();
    if (!ok) { fs::remove(temp, ec); error = L"write failed for temporary output"; return false; }
    if (!MoveFileExW(temp.c_str(), target.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        const DWORD native_error = GetLastError();
        fs::remove(temp, ec);
        error = L"atomic replace failed with Win32 error " + std::to_wstring(native_error);
        return false;
    }
    return true;
}

} // namespace

int RunPlugin(const std::wstring& root_directory, spice_sdk_log_func* sdk_log, const std::wstring& init_error) {
    const fs::path root(root_directory);
    Logger log(root / kLogName, sdk_log);
    try {
        log.Info(std::wstring(L"iidx-soundmix v") + kPluginVersion + L" starting");
        log.Info(L"root=" + root.wstring());
        if (!init_error.empty()) { log.Error(init_error); return 0; }

        const fs::path ini = root / kIniName;
        const fs::path mod_dir = root / L"data_mods" / kModFolderName;
        std::error_code ec;
        const bool mod_existed = fs::is_directory(mod_dir, ec);
        if (!mod_existed) {
            fs::create_directories(mod_dir, ec);
            if (ec) { log.Error(L"cannot create overlay directory " + mod_dir.wstring() + L": " + std::to_wstring(ec.value())); return 0; }
            log.Warning(L"overlay directory did not exist and was created now; if the game does not use the override on this first run, restart once");
        }
        CleanupGenerated(log, mod_dir);

        std::vector<std::uint8_t> config_bytes;
        if (!fs::is_regular_file(ini, ec) || !ReadAllBytes(ini, config_bytes)) {
            log.Warning(L"config missing or unreadable: " + ini.wstring() + L"; no overrides generated, original volumes remain");
            log.Info(L"done: generated=0");
            return 1;
        }
        log.Info(L"config=" + ini.wstring());

        const std::string utf8(reinterpret_cast<const char*>(config_bytes.data()), config_bytes.size());
        const IniParseResult parsed = ParseVolumeIni(utf8);
        for (const auto& diagnostic : parsed.diagnostics) log.Warning(L"config: " + diagnostic);

        const ResolveResult resolved = ResolveVolumeRules(parsed.entries, root.wstring());
        for (const auto& diagnostic : resolved.diagnostics) log.Warning(L"config: " + diagnostic);
        if (resolved.rules.empty()) {
            log.Warning(L"no active volume rules; all sounds remain at their original level");
            log.Info(L"done: generated=0");
            return 1;
        }

        std::vector<std::wstring> intended;
        for (const auto& rule : resolved.rules) {
            if (rule.volume < 100) intended.push_back(rule.relative_path.substr(5));
        }
        if (!WriteState(log, mod_dir, intended)) return 0;

        std::vector<std::wstring> generated;
        for (const auto& rule : resolved.rules) {
            log.Info(L"rule line " + std::to_wstring(rule.line) + L": " + rule.relative_path + L" = " + std::to_wstring(rule.volume));
            if (rule.volume == 100) { log.Info(L"left at original level (100): no override for " + rule.relative_path); continue; }

            const fs::path source = root / fs::path(rule.relative_path);
            std::vector<std::uint8_t> source_bytes;
            if (!ReadAllBytes(source, source_bytes)) { log.Warning(L"source missing or unreadable, left unchanged: " + source.wstring()); continue; }
            Sd9GainResult result = ApplySd9Gain(source_bytes, rule.volume);
            if (!result.ok) { log.Warning(L"unsupported or invalid audio, left unchanged: " + source.wstring() + L": " + result.error); continue; }

            const std::wstring relative_output = rule.relative_path.substr(5);
            const fs::path target = mod_dir / fs::path(relative_output);
            std::wstring write_error;
            if (!WriteGeneratedFile(target, result.bytes, write_error)) { log.Warning(L"cannot write override for " + rule.relative_path + L": " + write_error); continue; }
            generated.push_back(relative_output);
            log.Info(L"generated " + target.wstring() + L" bytes=" + std::to_wstring(result.bytes.size()) + L" blocks=" + std::to_wstring(result.info.blocks) + L" channels=" + std::to_wstring(result.info.channels));
        }

        if (!WriteState(log, mod_dir, generated)) return 0;
        log.Info(L"done: configured=" + std::to_wstring(resolved.rules.size()) + L" generated=" + std::to_wstring(generated.size()));
        return 1;
    } catch (const std::exception& ex) {
        std::wstring message(ex.what(), ex.what() + std::char_traits<char>::length(ex.what()));
        log.Error(L"unhandled exception: " + message);
        return 0;
    } catch (...) {
        log.Error(L"unhandled non-standard exception");
        return 0;
    }
}

} // namespace iidx_soundmix
