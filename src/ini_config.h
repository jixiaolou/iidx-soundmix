// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace iidx_soundmix {

struct IniEntry {
    std::size_t line = 0;
    std::wstring raw_path;
    std::optional<int> volume; // empty when the value was invalid
};

struct IniParseResult {
    std::vector<IniEntry> entries;
    std::vector<std::wstring> diagnostics;
};

struct NormalizedGamePath {
    std::wstring relative_path; // normalized, forward slashes, original spelling
    std::wstring folded_key;    // ASCII-folded relative_path for comparisons
};

struct VolumeRule {
    std::wstring relative_path;
    std::wstring folded_key;
    int volume = 100;
    std::size_t line = 0;
};

struct ResolveResult {
    std::vector<VolumeRule> rules;
    std::vector<std::wstring> diagnostics;
};

// Parse UTF-8 INI text. The only interpreted section is [Volumes].
// Entries with an invalid value are retained with an empty volume so they can
// disable an earlier valid assignment to the same path.
IniParseResult ParseVolumeIni(const std::string& utf8);

// Normalize a configured path against the game root. Only files below data/
// are accepted; traversal above the root and paths outside the root are rejected.
std::optional<NormalizedGamePath> NormalizeGamePath(
    const std::wstring& raw_path,
    const std::wstring& game_root,
    std::wstring& error);

// Apply last-occurrence-wins semantics after path normalization.
ResolveResult ResolveVolumeRules(
    const std::vector<IniEntry>& entries,
    const std::wstring& game_root);

} // namespace iidx_soundmix
