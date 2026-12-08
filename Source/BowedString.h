#pragma once
#include <cmath>
#include <array>
#include <algorithm>

// Digital waveguide bowed string (McIntyre/Schumacher/Woodhouse, Smith) with body resonator.
namespace rv
{
struct FracDelay
{
    static constexpr int size = 8192;
    std::array<float, size> buf {};
    int w = 0; float delay = 100.f; float last = 0.f;
    void clear() { buf.fill(0.f); last = 0.f; }
    float tick(float in)
    {
        buf[(size_t) w] = in;
        float rp = (float) w - delay; while (rp < 0) rp += size;
        int i0 = (int) rp; float fr = rp - (float) i0; int i1 = (i0 + 1) % size;
        last = buf[(size_t) i0] + fr * (buf[(size_t) i1] - buf[(size_t) i0]);
        w = (w + 1) % size;
        return last;
    }
};

struct Biquad
{
    float b0=0,b1=0,b2=0,a1=0,a2=0,z1=0,z2=0;
    void bandpass(double sr, double f, double q, double gain)
    {
        double w0 = 2.0 * 3.14159265358979 * f / sr, al = std::sin(w0) / (2 * q), a0 = 1 + al;
        b0 = (float) (gain * al / a0); b1 = 0; b2 = (float) (-gain * al / a0);
        a1 = (float) (-2 * std::cos(w0) / a0); a2 = (float) ((1 - al) / a0);
    }
    float process(float x) { float y = b0*x + z1; z1 = b1*x - a1*y + z2; z2 = b2*x - a2*y; return y; }
    void reset() { z1 = z2 = 0; }
};

enum class Instrument { Violin, Cello };

class BowedString
{
public:
    void prepare(double s) { sr = s; }
    void setInstrument(Instrument i)
    {
        inst = i;
        // Body modes: {freq, Q, gain}
        // Violin body: stronger low-mid wood modes and upper bridge/air resonances.
        // Cello coefficients below are intentionally preserved unchanged.
        static const float vio[6][3] = {{280,13,1.55f},{470,11,1.40f},{1050,7,0.88f},{2450,5.5f,1.22f},{3350,5,1.08f},{4700,4,0.58f}};
        static const float cel[6][3] = {{98,10,1.0f},{185,10,0.9f},{380,7,0.6f},{750,6,0.5f},{1500,5,0.45f},{2600,4,0.25f}};
        auto& m = (i == Instrument::Violin) ? vio : cel;
        for (int k = 0; k < 6; ++k) body[(size_t) k].bandpass(sr, std::min(m[k][0], (float) sr * 0.45f), m[k][1], m[k][2]);
    }
    void start(float freq, float velocity, float startDelaySamples, float detuneCents)
    {
        baseFreq = freq * std::pow(2.f, detuneCents / 1200.f);
        target = velocity; wait = (int) startDelaySamples; active = true; releasing = false;
        env = 0.f; vibPhase = (float) (detuneCents * 0.37f); // de-correlate players
    }
    void release() { releasing = true; }
    void hardReset() { neck.clear(); bridge.clear(); lp = 0; previousString = 0; for (auto& b : body) b.reset(); active = false; env = 0; }

    float bowPressure = 0.5f, bowPosition = 0.127f, brightness = 0.5f, vibRate = 5.5f, vibDepth = 0.2f, attack = 0.08f, rel = 0.25f;
    bool active = false;

    float tick()
    {
        // Keep the established Cello model completely unchanged; use the dedicated
        // bowed-stick/slip excitation only for Violin (including ensemble modes).
        if (inst == Instrument::Violin) return tickViolin();
        if (!active) return 0.f;
        if (wait > 0) { --wait; return 0.f; }
        // bow velocity envelope
        const float aCoef = 1.f / std::max(1.f, attack * (float) sr);
        const float rCoef = 1.f / std::max(1.f, rel * (float) sr);
        if (!releasing) env += (target - env) * aCoef * 4.f; else env -= env * rCoef * 4.f;

        vibPhase += vibRate / (float) sr; if (vibPhase > 1.f) vibPhase -= 1.f;
        const float vibEnv = std::min(1.f, env * 3.f);
        const float f = baseFreq * (1.f + 0.006f * vibDepth * vibEnv * std::sin(6.2831853f * vibPhase));
        float total = std::clamp((float) sr / f - 4.f, 2.f, (float) FracDelay::size - 4.f);
        bridge.delay = total * bowPosition; neck.delay = total * (1.f - bowPosition);

        const float bowVel = 0.03f + 0.2f * env;
        const float slope = 5.f - 4.f * bowPressure;
        const float lpc = 0.35f + 0.6f * brightness;
        lp += lpc * (bridge.last - lp);
        const float bridgeRefl = -lp * 0.995f;
        const float nutRefl = -neck.last;
        const float stringVel = bridgeRefl + nutRefl;
        const float dv = (releasing ? 0.f : bowVel) - stringVel;
        float fr = std::pow(std::abs(dv * slope + 0.001f) + 0.75f, -4.f);
        fr = std::clamp(fr, 0.01f, 0.98f);
        const float newVel = releasing && env < 0.001f ? 0.f : dv * fr * (releasing ? env / std::max(target, 1e-3f) : 1.f);
        neck.tick(bridgeRefl + newVel);
        bridge.tick(nutRefl + newVel);

        const float s = bridge.last;
        float out = s * 0.25f;
        for (auto& b : body) out += b.process(s);
        out *= (inst == Instrument::Violin ? 0.6f : 0.8f);

        if (releasing && env < 1e-4f)
        {
            if (std::abs(out) < 1e-5f && ++silent > (int) (sr * 0.05)) hardReset();
        }
        else silent = 0;
        if (!std::isfinite(out)) { hardReset(); return 0.f; }
        return out;
    }


private:
    float tickViolin()
    {
        if (!active) return 0.f;
        if (wait > 0) { --wait; return 0.f; }

        const float sampleRate = (float) sr;
        const float aCoef = 1.f / std::max(1.f, attack * sampleRate);
        const float rCoef = 1.f / std::max(1.f, rel * sampleRate);
        if (!releasing)
            env += (target - env) * std::min(1.f, aCoef * 4.f);
        else
            env -= env * std::min(1.f, rCoef * 4.f);

        // A violin bow has a firmer, more immediate bite than a cello bow.
        // Vibrato is introduced after the bow catches the string, like a player.
        vibPhase += vibRate / sampleRate;
        if (vibPhase >= 1.f) vibPhase -= 1.f;
        const float vibIn = std::min(1.f, env * 4.f);
        const float vibrato = 0.0080f * vibDepth * vibIn
                            * std::sin(6.2831853f * vibPhase);
        const float f = std::max(20.f, baseFreq * (1.f + vibrato));

        const float total = std::clamp(sampleRate / f - 4.f, 2.f,
                                       (float) FracDelay::size - 4.f);
        // Violin bow contact point is relatively close to the bridge.
        const float contact = std::clamp(bowPosition, 0.055f, 0.30f);
        bridge.delay = total * contact;
        neck.delay = total * (1.f - contact);

        const float pressure = std::clamp(bowPressure, 0.f, 1.f);
        const float bright = std::clamp(brightness, 0.f, 1.f);
        const float bowSpeed = (0.035f + 0.24f * env) * (0.75f + 0.5f * target);
        const float damping = 0.992f + 0.006f * bright;
        lp += (0.22f + 0.48f * bright) * (bridge.last - lp);

        const float bridgeWave = -lp * damping;
        const float nutWave = -neck.last * 0.9985f;
        const float stringVelocity = bridgeWave + nutWave;
        const float relativeVelocity = (releasing ? 0.f : bowSpeed) - stringVelocity;

        // Non-linear stick/slip friction curve. It creates the characteristic
        // bow grab, release and harmonic-rich excitation absent from the old
        // nearly static friction coefficient.
        const float frictionSharpness = 9.f + 34.f * pressure;
        const float friction = std::tanh(relativeVelocity * frictionSharpness);
        const float bowForce = (0.22f + 0.42f * pressure) * friction;
        const float releaseGain = releasing
            ? std::clamp(env / std::max(target, 1.0e-3f), 0.f, 1.f) : 1.f;
        const float excitation = releasing && env < 0.001f
            ? 0.f : bowForce * releaseGain;

        neck.tick(bridgeWave + excitation);
        bridge.tick(nutWave + excitation);

        const float stringSignal = bridge.last;
        // A little bridge noise gives the attack a rosin/string texture;
        // it is deterministic and tied to the excitation, not free-running.
        const float bowTexture = (stringSignal - previousString) * (0.035f + 0.045f * bright);
        previousString = stringSignal;

        float bodySignal = 0.f;
        for (auto& resonator : body)
            bodySignal += resonator.process(stringSignal);
        const float bodyMix = 0.82f + 0.14f * bright;
        float out = (0.18f * stringSignal + bodyMix * bodySignal + bowTexture) * 0.95f;

        if (releasing && env < 1.0e-4f)
        {
            if (std::abs(out) < 1.0e-5f && ++silent > (int) (sr * 0.05))
                hardReset();
        }
        else
            silent = 0;

        if (!std::isfinite(out))
        {
            hardReset();
            return 0.f;
        }
        return out;
    }

    double sr = 44100.0; Instrument inst = Instrument::Violin;
    FracDelay neck, bridge; std::array<Biquad, 6> body;
    float lp = 0, baseFreq = 440, target = 0, env = 0, vibPhase = 0, previousString = 0; int wait = 0, silent = 0; bool releasing = false;
};
}
