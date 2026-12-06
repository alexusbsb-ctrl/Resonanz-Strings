#pragma once

#include <algorithm>
#include <cmath>

namespace resonanz::dsp
{

/**
 * Estagio de pre-amplificador e timbre eletrico do Resonanz Guitar:
 * - Drive assimetrico estilo valvulado (limpo cristalino ate crunch harmonico)
 * - Controle de Tone passivo da guitarra
 * - Modelagem sutil de gabinete 1x12 (corte de agudos extremos + presenca + corpo)
 */
class ElectricGuitarAmp
{
public:
    void prepare (double newSampleRate) noexcept
    {
        sampleRate = (newSampleRate > 8000.0 && std::isfinite (newSampleRate)) ? newSampleRate : 44100.0;
        reset();
        updateFilters (0.65f);
    }

    void reset() noexcept
    {
        toneZ1 = toneZ2 = 0.0f;
        cabZ1 = cabZ2 = 0.0f;
        bodyZ1 = bodyZ2 = 0.0f;
    }

    void updateFilters (float toneNormalized) noexcept
    {
        constexpr float twoPi = 6.28318530717958647692f;
        const float sr = static_cast<float> (sampleRate);

        // Controle Tone da guitarra: 1.2 kHz a 7.2 kHz
        const float clampedTone = std::clamp (toneNormalized, 0.0f, 1.0f);
        const float toneHz = std::clamp (1200.0f * std::pow (6.0f, clampedTone), 900.0f, sr * 0.40f);
        computeLowpass (toneHz, 0.78f, toneB0, toneB1, toneB2, toneA1, toneA2);

        // Rolagem natural de falante de guitarra (~5.4 kHz)
        const float cabHz = std::clamp (5400.0f, 1500.0f, sr * 0.40f);
        computeLowpass (cabHz, 0.85f, cabB0, cabB1, cabB2, cabA1, cabA2);

        // Ressonancia sutil do corpo/gabinete (~145 Hz, +2.5 dB)
        const float bodyHz = std::clamp (145.0f, 60.0f, sr * 0.15f);
        const float omega = twoPi * bodyHz / sr;
        const float sinW = std::sin (omega);
        const float cosW = std::cos (omega);
        const float a = std::pow (10.0f, 2.5f / 40.0f);
        const float alpha = sinW / (2.0f * 1.1f);
        const float a0 = 1.0f + alpha / a;

        bodyB0 = (1.0f + alpha * a) / a0;
        bodyB1 = (-2.0f * cosW) / a0;
        bodyB2 = (1.0f - alpha * a) / a0;
        bodyA1 = (-2.0f * cosW) / a0;
        bodyA2 = (1.0f - alpha / a) / a0;
    }

    float processSample (float x, float driveAmount) noexcept
    {
        const float drive = std::clamp (driveAmount, 0.0f, 1.0f);
        // Ganho de entrada de 1.0x (clean) ate 9.0x (crunch quente)
        const float preGain = 1.0f + drive * drive * 8.5f;
        const float driven = x * preGain;

        // Saturacao assimetrica suave (harmonicos pares + impares)
        float shaped = 0.0f;
        if (drive <= 0.01f)
        {
            shaped = driven;
        }
        else
        {
            const float bias = 0.08f * drive;
            shaped = std::tanh (driven + bias) - std::tanh (bias);
            // Compensa ganho percebido conforme drive aumenta
            shaped *= 1.0f / (1.0f + 0.55f * drive);
        }

        // Corpo -> Tone -> Gabinete
        const float withBody = runBiquad (shaped, bodyB0, bodyB1, bodyB2, bodyA1, bodyA2, bodyZ1, bodyZ2);
        const float withTone = runBiquad (withBody, toneB0, toneB1, toneB2, toneA1, toneA2, toneZ1, toneZ2);
        return runBiquad (withTone, cabB0, cabB1, cabB2, cabA1, cabA2, cabZ1, cabZ2);
    }

private:
    void computeLowpass (float cutoffHz, float q, float& b0, float& b1, float& b2, float& a1, float& a2) const noexcept
    {
        constexpr float twoPi = 6.28318530717958647692f;
        const float omega = twoPi * cutoffHz / static_cast<float> (sampleRate);
        const float sinW = std::sin (omega);
        const float cosW = std::cos (omega);
        const float alpha = sinW / (2.0f * q);
        const float a0 = 1.0f + alpha;

        b0 = ((1.0f - cosW) * 0.5f) / a0;
        b1 = (1.0f - cosW) / a0;
        b2 = b0;
        a1 = (-2.0f * cosW) / a0;
        a2 = (1.0f - alpha) / a0;
    }

    static inline float runBiquad (float x, float b0, float b1, float b2, float a1, float a2, float& z1, float& z2) noexcept
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        if (! std::isfinite (y) || std::abs (y) < 1.0e-15f)
        {
            z1 = 0.0f;
            z2 = 0.0f;
            return 0.0f;
        }
        return y;
    }

    double sampleRate = 44100.0;
    float toneB0 = 1.0f, toneB1 = 0.0f, toneB2 = 0.0f, toneA1 = 0.0f, toneA2 = 0.0f;
    float cabB0 = 1.0f, cabB1 = 0.0f, cabB2 = 0.0f, cabA1 = 0.0f, cabA2 = 0.0f;
    float bodyB0 = 1.0f, bodyB1 = 0.0f, bodyB2 = 0.0f, bodyA1 = 0.0f, bodyA2 = 0.0f;

    float toneZ1 = 0.0f, toneZ2 = 0.0f;
    float cabZ1 = 0.0f, cabZ2 = 0.0f;
    float bodyZ1 = 0.0f, bodyZ2 = 0.0f;
};

} // namespace resonanz::dsp
