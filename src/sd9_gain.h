// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace iidx_soundmix {

struct Sd9GainInfo {
    std::uint32_t channels = 0;
    std::uint32_t sample_rate = 0;
    std::uint32_t block_align = 0;
    std::uint32_t samples_per_block = 0;
    std::uint32_t blocks = 0;
};

struct Sd9GainResult {
    bool ok = false;
    std::vector<std::uint8_t> bytes;
    Sd9GainInfo info;
    std::wstring error;
};

// Return a copy of an SD9-wrapped RIFF/WAVE MS-ADPCM file whose decoded
// amplitude is scaled by volume/100. The original buffer is never modified.
Sd9GainResult ApplySd9Gain(const std::vector<std::uint8_t>& source, int volume);

} // namespace iidx_soundmix
