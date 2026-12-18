// SPDX-License-Identifier: GPL-3.0-only
#include "sd9_gain.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>

namespace iidx_soundmix {
namespace {

constexpr std::size_t kRiffOffset = 32;

std::uint16_t ReadU16(const std::vector<std::uint8_t>& b, std::size_t at) {
    return static_cast<std::uint16_t>(b[at] | (static_cast<std::uint16_t>(b[at + 1]) << 8));
}

std::int16_t ReadS16(const std::vector<std::uint8_t>& b, std::size_t at) {
    return static_cast<std::int16_t>(ReadU16(b, at));
}

std::uint32_t ReadU32(const std::vector<std::uint8_t>& b, std::size_t at) {
    return static_cast<std::uint32_t>(b[at]) |
           (static_cast<std::uint32_t>(b[at + 1]) << 8) |
           (static_cast<std::uint32_t>(b[at + 2]) << 16) |
           (static_cast<std::uint32_t>(b[at + 3]) << 24);
}

void WriteS16(std::vector<std::uint8_t>& b, std::size_t at, std::int16_t value) {
    const auto u = static_cast<std::uint16_t>(value);
    b[at] = static_cast<std::uint8_t>(u & 0xFF);
    b[at + 1] = static_cast<std::uint8_t>((u >> 8) & 0xFF);
}

std::int16_t ScaleSample(std::int16_t value, int percent) {
    const std::int64_t product = static_cast<std::int64_t>(value) * percent;
    std::int64_t rounded;
    if (product >= 0) rounded = (product + 50) / 100;
    else rounded = -((-product + 50) / 100);
    if (rounded > std::numeric_limits<std::int16_t>::max()) rounded = std::numeric_limits<std::int16_t>::max();
    if (rounded < std::numeric_limits<std::int16_t>::min()) rounded = std::numeric_limits<std::int16_t>::min();
    return static_cast<std::int16_t>(rounded);
}

bool FourCc(const std::vector<std::uint8_t>& b, std::size_t at, const char (&tag)[5]) {
    return std::memcmp(b.data() + at, tag, 4) == 0;
}

Sd9GainResult Fail(std::wstring message) {
    Sd9GainResult result;
    result.error = std::move(message);
    return result;
}

} // namespace

Sd9GainResult ApplySd9Gain(const std::vector<std::uint8_t>& source, int volume) {
    if (volume < 1 || volume > 100) return Fail(L"volume must be from 1 to 100");
    if (source.size() < kRiffOffset + 12) return Fail(L"file is too small for an SD9 RIFF header");
    if (source[0] != 'S' || source[1] != 'D' || source[2] != '9' || source[3] != 0) return Fail(L"outer header is not SD9");
    if (!FourCc(source, kRiffOffset, "RIFF") || !FourCc(source, kRiffOffset + 8, "WAVE")) return Fail(L"payload is not RIFF/WAVE");

    const std::uint32_t riff_size = ReadU32(source, kRiffOffset + 4);
    if (static_cast<std::uint64_t>(kRiffOffset) + 8 + riff_size != source.size()) return Fail(L"RIFF size does not match file size");

    bool have_fmt = false;
    bool have_data = false;
    std::uint32_t format_tag = 0, channels = 0, sample_rate = 0, block_align = 0;
    std::uint16_t bits_per_sample = 0, samples_per_block = 0, num_coefficients = 0;
    std::size_t fmt_payload = 0, fmt_size = 0, data_payload = 0, data_size = 0;

    std::size_t pos = kRiffOffset + 12;
    while (pos + 8 <= source.size()) {
        if (pos + 8 < pos) return Fail(L"RIFF chunk offset overflow");
        const std::uint32_t chunk_size = ReadU32(source, pos + 4);
        const std::size_t payload = pos + 8;
        if (chunk_size > source.size() - payload) return Fail(L"truncated RIFF chunk");
        if (FourCc(source, pos, "fmt ")) {
            fmt_payload = payload; fmt_size = chunk_size; have_fmt = true;
        } else if (FourCc(source, pos, "data")) {
            data_payload = payload; data_size = chunk_size; have_data = true;
        }
        const std::uint64_t next = static_cast<std::uint64_t>(payload) + chunk_size + (chunk_size & 1u);
        if (next > source.size()) { pos = source.size(); break; }
        pos = static_cast<std::size_t>(next);
    }
    if (!have_fmt || !have_data) return Fail(L"missing fmt or data chunk");
    if (fmt_size < 22) return Fail(L"fmt chunk is too small for MS-ADPCM metadata");

    format_tag = ReadU16(source, fmt_payload);
    channels = ReadU16(source, fmt_payload + 2);
    sample_rate = ReadU32(source, fmt_payload + 4);
    block_align = ReadU16(source, fmt_payload + 12);
    bits_per_sample = ReadU16(source, fmt_payload + 14);
    samples_per_block = ReadU16(source, fmt_payload + 18);
    num_coefficients = ReadU16(source, fmt_payload + 20);
    if (format_tag != 2) return Fail(L"only MS-ADPCM (WAVE format tag 2) is supported");
    if (channels != 1 && channels != 2) return Fail(L"only mono or stereo MS-ADPCM is supported");
    if (sample_rate == 0 || bits_per_sample != 4 || samples_per_block == 0 || num_coefficients == 0) return Fail(L"invalid MS-ADPCM format metadata");

    const std::size_t header_bytes = channels == 1 ? 7 : 14;
    if (block_align <= header_bytes) return Fail(L"invalid MS-ADPCM block alignment");
    if (data_size == 0 || data_size % block_align != 0) return Fail(L"data chunk is not a whole number of MS-ADPCM blocks");

    Sd9GainResult result;
    result.bytes = source;
    result.info = Sd9GainInfo{channels, sample_rate, block_align, samples_per_block, static_cast<std::uint32_t>(data_size / block_align)};
    if (volume == 100) { result.ok = true; return result; }

    const std::size_t blocks = data_size / block_align;
    for (std::size_t block = 0; block < blocks; ++block) {
        const std::size_t base = data_payload + block * block_align;
        if (channels == 1) {
            for (const std::size_t field : {std::size_t(1), std::size_t(3), std::size_t(5)}) {
                WriteS16(result.bytes, base + field, ScaleSample(ReadS16(source, base + field), volume));
            }
        } else {
            for (std::size_t channel = 0; channel < 2; ++channel) {
                for (const std::size_t field : {std::size_t(2) + 2 * channel, std::size_t(6) + 2 * channel, std::size_t(10) + 2 * channel}) {
                    WriteS16(result.bytes, base + field, ScaleSample(ReadS16(source, base + field), volume));
                }
            }
        }
    }
    result.ok = true;
    return result;
}

} // namespace iidx_soundmix
