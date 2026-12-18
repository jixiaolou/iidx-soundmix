// SPDX-License-Identifier: GPL-3.0-only
#include "../src/ini_config.h"
#include "../src/sd9_gain.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using namespace iidx_soundmix;

namespace {
int g_failures = 0;
void Check(bool condition, const char* message) {
    if (!condition) { ++g_failures; std::cerr << "FAIL: " << message << "\n"; }
}

std::string ReadText(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

std::vector<std::uint8_t> ReadBytes(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    return std::vector<std::uint8_t>(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

bool WriteBytes(const fs::path& path, const std::vector<std::uint8_t>& bytes) {
    std::error_code ec;
    fs::create_directories(path.parent_path(), ec);
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    return out.good();
}

const VolumeRule* FindRule(const ResolveResult& result, const std::wstring& relative) {
    for (const auto& rule : result.rules) if (rule.relative_path == relative) return &rule;
    return nullptr;
}

std::size_t FindDataPayload(const std::vector<std::uint8_t>& bytes) {
    for (std::size_t i = 32; i + 8 <= bytes.size(); ++i) {
        if (bytes[i] == 'd' && bytes[i + 1] == 'a' && bytes[i + 2] == 't' && bytes[i + 3] == 'a') return i + 8;
    }
    return 0;
}

void TestConfig(const fs::path& root) {
    const IniParseResult defaults = ParseVolumeIni(ReadText(root / L"iidx-soundmix.ini"));
    Check(defaults.entries.size() == 2, "default INI must contain exactly two Volumes entries");
    const ResolveResult default_rules = ResolveVolumeRules(defaults.entries, root.wstring());
    Check(default_rules.rules.size() == 2, "default INI must resolve to exactly two active rules");
    Check(default_rules.diagnostics.empty(), "default INI must have no diagnostics");
    const VolumeRule* l2 = FindRule(default_rules, L"data/sound/system/0/syssd_bgm_default_l2.sd9");
    const VolumeRule* l3 = FindRule(default_rules, L"data/sound/system/0/syssd_bgm_default_l3.sd9");
    Check(l2 && l2->volume == 30, "A13 default must be 30");
    Check(l3 && l3->volume == 30, "A15 default must be 30");

    const std::string synthetic =
        "\xEF\xBB\xBF# comment\r\n"
        "[ Other ]\r\n"
        "data/sound/ignored.sd9 = 5\r\n"
        "[ volumes ]\r\n"
        "; comment\r\n"
        "data/sound/system/0/a.sd9 = 60\r\n"
        "data\\sound\\system\\0\\A.sd9 = 40\r\n"
        "C:\\Game\\data\\sound\\system\\0\\abs.sd9 = 70\r\n"
        "./data/sound/system/0/dot.sd9 = 25\r\n"
        "data/sound/system/0/dot.sd9 = abc\r\n"
        "data/sound/system/0/c.sd9 = 100\r\n"
        "data/sound/system/0/bad-range.sd9 = 101\r\n"
        "../escape.sd9 = 20\r\n"
        "E:/Other/data/sound/x.sd9 = 30\r\n"
        "data_mods/nope.sd9 = 30\r\n"
        "data/sound/system/0/zero.sd9 = 0\r\n";
    const IniParseResult parsed = ParseVolumeIni(synthetic);
    Check(parsed.entries.size() == 11, "all assignments in Volumes must be retained for last-wins handling");
    Check(parsed.diagnostics.size() >= 3, "invalid and out-of-range values must produce diagnostics");
    const ResolveResult rules = ResolveVolumeRules(parsed.entries, L"C:/Game");
    Check(rules.rules.size() == 3, "synthetic config must resolve to a, abs and c only");
    Check(FindRule(rules, L"data/sound/system/0/a.sd9") && FindRule(rules, L"data/sound/system/0/a.sd9")->volume == 40, "last normalized duplicate must win");
    Check(FindRule(rules, L"data/sound/system/0/abs.sd9") && FindRule(rules, L"data/sound/system/0/abs.sd9")->volume == 70, "absolute path inside game root must be accepted");
    Check(FindRule(rules, L"data/sound/system/0/c.sd9") && FindRule(rules, L"data/sound/system/0/c.sd9")->volume == 100, "100 must be a valid rule");
    Check(FindRule(rules, L"data/sound/system/0/dot.sd9") == nullptr, "later invalid value must disable earlier valid duplicate");
    Check(FindRule(rules, L"data/sound/system/0/zero.sd9") == nullptr, "zero must be rejected");
    Check(rules.diagnostics.size() >= 6, "invalid values and unsafe paths must be diagnosed");

    const IniParseResult missing = ParseVolumeIni("[Other]\nx = 30\n");
    Check(missing.entries.empty() && !missing.diagnostics.empty(), "missing Volumes section must be diagnosed");
    std::wstring error;
    Check(!NormalizeGamePath(L"../outside.sd9", L"C:/Game", error), "path traversal must be rejected");
    Check(!NormalizeGamePath(L"E:/elsewhere/data/a.sd9", L"C:/Game", error), "outside absolute path must be rejected");
    Check(!NormalizeGamePath(L"data_mods/a.sd9", L"C:/Game", error), "non-data path must be rejected");
}

void TestAudio(const fs::path& root, const fs::path& test_out) {
    struct Item { const wchar_t* name; const wchar_t* source; int base_blocks; };
    const Item items[] = {
        {L"l2", L"data/sound/system/0/syssd_bgm_default_l2.sd9", 4090},
        {L"l3", L"data/sound/system/0/syssd_bgm_default_l3.sd9", 3966},
    };
    const int levels[] = {100, 50, 30, 20, 10, 1};
    std::error_code ec;
    fs::remove_all(test_out, ec);
    fs::create_directories(test_out, ec);
    for (const auto& item : items) {
        const auto source = ReadBytes(root / item.source);
        Check(!source.empty(), "real SD9 fixture must be readable");
        const std::size_t data_payload = FindDataPayload(source);
        Check(data_payload != 0, "data chunk must exist in real fixture");
        for (const int level : levels) {
            const Sd9GainResult result = ApplySd9Gain(source, level);
            Check(result.ok, "real fixture must be supported");
            Check(result.info.channels == 2 && result.info.block_align == 256 && result.info.sample_rate == 44100, "real fixture format must be stereo 44.1k/block256");
            Check(result.info.blocks == static_cast<std::uint32_t>(item.base_blocks), "block count must be unchanged");
            Check(result.bytes.size() == source.size(), "output size must equal source size");
            if (level == 100) { Check(result.bytes == source, "100 must return byte-identical data"); continue; }
            bool nibbles_unchanged = true; std::size_t changed = 0;
            for (std::size_t i = 0; i < source.size(); ++i) {
                if (source[i] == result.bytes[i]) continue;
                ++changed;
                if (i < data_payload || (i - data_payload) % 256 >= 14) nibbles_unchanged = false;
            }
            Check(changed > 0, "attenuation must change some block header fields");
            Check(nibbles_unchanged, "only stereo MS-ADPCM header bytes may change");
            Check(WriteBytes(test_out / (std::wstring(item.name) + L"_" + std::to_wstring(level) + L".sd9"), result.bytes), "write test output");
        }
    }
    const auto valid = ReadBytes(root / L"data/sound/system/0/syssd_bgm_default_l2.sd9");
    Check(!ApplySd9Gain(valid, 0).ok, "volume zero must fail core validation");
    Check(!ApplySd9Gain(valid, 101).ok, "volume 101 must fail core validation");
    std::vector<std::uint8_t> fake = valid; fake[52] = 1; fake[53] = 0;
    Check(!ApplySd9Gain(fake, 30).ok, "non MS-ADPCM file must be rejected");
}

} // namespace

int wmain(int argc, wchar_t** argv) {
    if (argc < 2 || argc > 3) { std::fwprintf(stderr, L"usage: test_core <repo-root> [game-root]\n"); return 2; }
    const fs::path repo = fs::path(argv[1]);
    const fs::path output = fs::path(L"build/test_audio");
    TestConfig(repo);
    if (argc == 3) {
        TestAudio(fs::path(argv[2]), output);
    } else {
        std::cout << "SKIP: real A13/A15 audio cases (pass a game root as the second argument)\n";
    }
    if (g_failures == 0) { std::cout << "PASS: configuration, path policy and SD9 core tests\n"; return 0; }
    std::cerr << "FAILURES: " << g_failures << "\n";
    return 1;
}
