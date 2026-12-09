#pragma once
#include <algorithm>
#include <cmath>

namespace resonanz {
// Always enabled. Shared detector preserves the stereo image. Zero lookahead.
class OutputSafety {
public:
    static constexpr float ceiling = 0.891250938f; // -1 dBFS
    static float sanitize(float x) noexcept {
        return std::isfinite(x) && std::abs(x) >= 1.0e-20f ? x : 0.0f;
    }
    void prepare(double sampleRate) noexcept {
        const auto sr = std::isfinite(sampleRate) && sampleRate > 0 ? sampleRate : 44100.0;
        release = std::exp(-1.0 / (0.08 * sr));
        reset();
    }
    void reset() noexcept { gain = 1.0f; }
    void process(float* frame, int channels) noexcept {
        float peak = 0.0f;
        for (int c = 0; c < channels; ++c) {
            frame[c] = sanitize(frame[c]);
            peak = std::max(peak, std::abs(frame[c]));
        }
        const double target = peak > ceiling ? static_cast<double>(ceiling) / peak : 1.0;
        gain = target < gain ? target : release * gain + (1.0f - release) * target;
        for (int c = 0; c < channels; ++c) {
            const float x = static_cast<float>(frame[c] * gain);
            constexpr float knee = 0.75f;
            const float magnitude = std::abs(x);
            const float shaped = magnitude <= knee ? magnitude :
                knee + (ceiling - knee) * std::tanh((magnitude - knee) / (ceiling - knee));
            frame[c] = sanitize(std::clamp(std::copysign(shaped, x), -ceiling, ceiling));
        }
    }
private:
    double gain = 1.0, release = 0.999;
};
}
