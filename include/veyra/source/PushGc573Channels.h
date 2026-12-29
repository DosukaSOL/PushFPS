#pragma once
// PushFPS: the 8-channel HDMI LPCM output of the AVerMedia GC573 (pin 2), 16-bit interleaved.
//
// The driver labels it 7.1 in WAVE order (FL FR FC LFE BL BR SL SR). HDMI itself carries LFE before FC
// (CTA-861 speaker allocation), so a driver that passes HDMI's order through puts voices on the subwoofer.
// swapCentreLfe() is the correction for that, chosen by the user. Gc573Levels measures every channel as
// delivered, before any correction or downmix, so a log says where the voices really arrive.
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>
namespace veyra::source {
inline constexpr size_t kGc573Channels = 8;
inline constexpr size_t kGc573FrameBytes = kGc573Channels * sizeof(int16_t);

// A corrected copy: the driver owns its buffer and it is never written to. Bytes after the last whole
// frame are copied as they are.
inline const std::vector<uint8_t>& swapCentreLfe(const uint8_t* bytes, size_t size, std::vector<uint8_t>& out) {
    out.assign(bytes, bytes + size);
    for (size_t at = 0; at + kGc573FrameBytes <= size; at += kGc573FrameBytes) {
        std::memcpy(out.data() + at + 2 * sizeof(int16_t), bytes + at + 3 * sizeof(int16_t), sizeof(int16_t));
        std::memcpy(out.data() + at + 3 * sizeof(int16_t), bytes + at + 2 * sizeof(int16_t), sizeof(int16_t));
    }
    return out;
}

class Gc573Levels {
public:
    void add(const uint8_t* bytes, size_t size) {
        for (size_t at = 0; at + kGc573FrameBytes <= size; at += kGc573FrameBytes, ++frames_)
            for (size_t c = 0; c < kGc573Channels; ++c) {
                int16_t v = 0;
                std::memcpy(&v, bytes + at + c * sizeof(v), sizeof(v));
                sum_[c] += double(v) * v;
            }
    }
    size_t frames() const { return frames_; }
    // RMS in dBFS for every channel since the last call; -120 is silence.
    std::array<double, kGc573Channels> take() {
        std::array<double, kGc573Channels> db{};
        for (size_t c = 0; c < kGc573Channels; ++c) {
            const double rms = frames_ ? std::sqrt(sum_[c] / double(frames_)) / 32768.0 : 0;
            db[c] = rms > 1e-6 ? 20 * std::log10(rms) : -120;
        }
        sum_ = {};
        frames_ = 0;
        return db;
    }
private:
    std::array<double, kGc573Channels> sum_{};
    size_t frames_ = 0;
};
}
