#pragma once
#include <algorithm>
#include <cmath>

namespace resonanz {
// The final sample boundary is independent of the synthesis engine.
class OutputSafety {
public:
    static constexpr float ceiling = 0.891250938f; // -1 dBFS
    void prepare(double sampleRate) noexcept {
        const double sr = std::isfinite(sampleRate) && sampleRate > 0 ? sampleRate : 48000.0;
        release = static_cast<float>(std::exp(-1.0 / (0.080 * sr)));
        reset();
    }
    void reset() noexcept { gain = 1.0f; }
    static float sanitize(float sample) noexcept {
        if (!std::isfinite(sample) || std::abs(sample) < 1.0e-20f) return 0.0f;
        return sample;
    }
    void process(float& left, float& right) noexcept {
        left = sanitize(left);
        right = sanitize(right);
        const float peak = std::max(std::abs(left), std::abs(right));
        const float required = peak > ceiling ? ceiling / peak : 1.0f;
        // Instantaneous linked-stereo attack, 80 ms recovery. No lookahead/latency.
        gain = required < gain ? required : required + release * (gain - required);
        if (!std::isfinite(gain)) gain = 0.0f;
        left = sanitize(std::clamp(left * gain, -ceiling, ceiling));
        right = sanitize(std::clamp(right * gain, -ceiling, ceiling));
    }
private:
    float gain = 1.0f, release = 0.999f;
};
}
