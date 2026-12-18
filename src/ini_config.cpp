// SPDX-License-Identifier: GPL-3.0-only
#include "ini_config.h"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <algorithm>
#include <cwctype>
#include <filesystem>
#include <map>
#include <sstream>

namespace iidx_soundmix {
namespace {

std::wstring Trim(const std::wstring& value) {
    std::size_t first = 0;
    while (first < value.size() && std::iswspace(value[first])) ++first;
    std::size_t last = value.size();
    while (last > first && std::iswspace(value[last - 1])) --last;
    return value.substr(first, last - first);
}

wchar_t FoldChar(wchar_t ch) {
    return (ch >= L'A' && ch <= L'Z') ? static_cast<wchar_t>(ch + (L'a' - L'A')) : ch;
}

std::wstring FoldAscii(const std::wstring& value) {
    std::wstring result(value);
    for (auto& ch : result) ch = FoldChar(ch);
    return result;
}

bool StartsWithNoCase(const std::wstring& value, const std::wstring& prefix) {
    if (value.size() < prefix.size()) return false;
    for (std::size_t i = 0; i < prefix.size(); ++i) {
        if (FoldChar(value[i]) != FoldChar(prefix[i])) return false;
    }
    return true;
}

bool DecodeUtf8(const std::string& bytes, std::wstring& out) {
    out.clear();
    if (bytes.empty()) return true;
    const int needed = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, bytes.data(),
                                           static_cast<int>(bytes.size()), nullptr, 0);
    if (needed <= 0) return false;
    out.resize(static_cast<std::size_t>(needed));
    return MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, bytes.data(),
                               static_cast<int>(bytes.size()), out.data(), needed) == needed;
}

std::wstring StripTrailingSlash(std::wstring value) {
    while (value.size() > 1 && value.back() == L'/') value.pop_back();
    return value;
}

} // namespace

IniParseResult ParseVolumeIni(const std::string& utf8) {
    IniParseResult result;
    std::string text = utf8;
    if (text.size() >= 3 && static_cast<unsigned char>(text[0]) == 0xEF &&
        static_cast<unsigned char>(text[1]) == 0xBB && static_cast<unsigned char>(text[2]) == 0xBF) {
        text.erase(0, 3);
    }

    std::wstring section;
    bool saw_volumes = false;
    std::size_t line_number = 0;
    std::size_t start = 0;
    while (start <= text.size()) {
        const std::size_t newline = text.find('\n', start);
        const std::size_t end = newline == std::string::npos ? text.size() : newline;
        std::string raw_line = text.substr(start, end - start);
        if (!raw_line.empty() && raw_line.back() == '\r') raw_line.pop_back();
        ++line_number;

        std::wstring line;
        if (!DecodeUtf8(raw_line, line)) {
            result.diagnostics.push_back(L"line " + std::to_wstring(line_number) + L": invalid UTF-8; line ignored");
        } else {
            const std::wstring trimmed = Trim(line);
            if (!trimmed.empty() && trimmed[0] != L';' && trimmed[0] != L'#') {
                if (trimmed.front() == L'[') {
                    const std::size_t close = trimmed.find(L']');
                    if (close == std::wstring::npos) {
                        result.diagnostics.push_back(L"line " + std::to_wstring(line_number) + L": malformed section header");
                    } else {
                        section = FoldAscii(Trim(trimmed.substr(1, close - 1)));
                        if (section == L"volumes") saw_volumes = true;
                    }
                } else if (section == L"volumes") {
                    const std::size_t equals = trimmed.find(L'=');
                    if (equals == std::wstring::npos) {
                        result.diagnostics.push_back(L"line " + std::to_wstring(line_number) + L": expected path=volume; line ignored");
                    } else {
                        const std::wstring key = Trim(trimmed.substr(0, equals));
                        const std::wstring value = Trim(trimmed.substr(equals + 1));
                        if (key.empty()) {
                            result.diagnostics.push_back(L"line " + std::to_wstring(line_number) + L": empty path; line ignored");
                        } else {
                            std::optional<int> parsed;
                            if (!value.empty() &&
                                std::all_of(value.begin(), value.end(), [](wchar_t ch) { return ch >= L'0' && ch <= L'9'; })) {
                                int number = 0;
                                bool overflow = false;
                                for (wchar_t ch : value) {
                                    number = number * 10 + static_cast<int>(ch - L'0');
                                    if (number > 100) { overflow = true; break; }
                                }
                                if (!overflow && number >= 1 && number <= 100) parsed = number;
                            }
                            if (!parsed) {
                                result.diagnostics.push_back(L"line " + std::to_wstring(line_number) + L": invalid volume for " + key + L"; use an integer from 1 to 100");
                            }
                            result.entries.push_back(IniEntry{line_number, key, parsed});
                        }
                    }
                }
            }
        }

        if (newline == std::string::npos) break;
        start = newline + 1;
    }

    if (!saw_volumes) result.diagnostics.push_back(L"missing [Volumes] section");
    return result;
}

std::optional<NormalizedGamePath> NormalizeGamePath(
    const std::wstring& raw_path,
    const std::wstring& game_root,
    std::wstring& error) {
    error.clear();
    std::wstring input = Trim(raw_path);
    std::replace(input.begin(), input.end(), L'\\', L'/');
    if (input.empty()) { error = L"empty path"; return std::nullopt; }

    try {
        std::wstring relative;
        const bool drive_absolute = input.size() >= 2 && input[1] == L':' && std::iswalpha(input[0]);
        if (drive_absolute || input.starts_with(L"//")) {
            if (!drive_absolute) { error = L"UNC paths are not supported"; return std::nullopt; }
            const std::wstring normalized_input = StripTrailingSlash(std::filesystem::path(input).lexically_normal().generic_wstring());
            const std::wstring normalized_root = StripTrailingSlash(std::filesystem::path(game_root).lexically_normal().generic_wstring());
            if (normalized_root.empty() || !StartsWithNoCase(normalized_input, normalized_root + L"/")) {
                error = L"absolute path is outside the game root"; return std::nullopt;
            }
            relative = normalized_input.substr(normalized_root.size() + 1);
        } else {
            if (input.front() == L'/') { error = L"root-relative paths without a drive are not supported"; return std::nullopt; }
            relative = std::filesystem::path(input).lexically_normal().generic_wstring();
        }
        std::replace(relative.begin(), relative.end(), L'\\', L'/');
        if (relative == L".." || relative.starts_with(L"../") || relative.find(L"/../") != std::wstring::npos) {
            error = L"path traversal is outside the game root"; return std::nullopt;
        }
        const std::wstring folded = FoldAscii(relative);
        if (!folded.starts_with(L"data/") || folded.size() <= 5) {
            error = L"only files under data/ may be controlled"; return std::nullopt;
        }
        return NormalizedGamePath{relative, folded};
    } catch (const std::exception& ex) {
        error = L"path normalization failed: " + std::wstring(ex.what(), ex.what() + std::char_traits<char>::length(ex.what()));
        return std::nullopt;
    }
}

ResolveResult ResolveVolumeRules(
    const std::vector<IniEntry>& entries,
    const std::wstring& game_root) {
    ResolveResult result;
    std::map<std::wstring, VolumeRule> active;
    for (const auto& entry : entries) {
        std::wstring error;
        const auto normalized = NormalizeGamePath(entry.raw_path, game_root, error);
        if (!normalized) {
            result.diagnostics.push_back(L"line " + std::to_wstring(entry.line) + L": " + entry.raw_path + L": " + error);
            continue;
        }
        if (!entry.volume) {
            active.erase(normalized->folded_key);
            result.diagnostics.push_back(L"line " + std::to_wstring(entry.line) + L": disabled " + normalized->relative_path + L" because its last value was invalid");
            continue;
        }
        const auto existing = active.find(normalized->folded_key);
        if (existing != active.end()) {
            existing->second.volume = *entry.volume;
            existing->second.line = entry.line;
        } else {
            active.emplace(normalized->folded_key, VolumeRule{normalized->relative_path, normalized->folded_key, *entry.volume, entry.line});
        }
    }
    for (auto& [key, rule] : active) result.rules.push_back(rule);
    return result;
}

} // namespace iidx_soundmix
