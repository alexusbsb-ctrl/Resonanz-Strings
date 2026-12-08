#pragma once
#include <cmath>
#include <algorithm>
// Output protection: NaN/Inf/denormal sanitizer + peak limiter + soft clipper + hard ceiling.
namespace rv
{
class SafetyLimiter
{
public:
    void prepare(double s) { sr = s; gain = 1.f; }
    void process(float* const* ch, int numCh, int n, float ceilingDb, bool clipOn)
    {
        const float ceiling = std::pow(10.f, ceilingDb / 20.f);
        const float relC = std::exp(-1.f / (0.08f * (float) sr));
        for (int i = 0; i < n; ++i)
        {
            float peak = 0.f;
            for (int c = 0; c < numCh; ++c)
            {
                float& x = ch[c][i];
                if (!std::isfinite(x)) x = 0.f;
                if (std::abs(x) < 1.0e-15f) x = 0.f; // flush denormals
                peak = std::max(peak, std::abs(x));
            }
            float tg = peak > ceiling ? ceiling / peak : 1.f;
            gain = tg < gain ? tg : tg + (gain - tg) * relC; // instant attack, smooth release
            if (gain < 1.0e-15f) gain = 0.f;
            for (int c = 0; c < numCh; ++c)
            {
                float y = ch[c][i] * gain;
                if (clipOn) y = ceiling * std::tanh(y / ceiling);
                ch[c][i] = std::clamp(y, -ceiling, ceiling);
            }
        }
        if (!std::isfinite(gain)) gain = 1.f;
    }
private:
    double sr = 44100.0; float gain = 1.f;
};
}
