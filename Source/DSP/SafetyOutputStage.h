#pragma once

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>

namespace resonanz::dsp
{

enum class LimiterMode : int
{
    LimiterAndSoftClip = 0,
    SoftClipOnly = 1,
    BrickwallLimiter = 2
};

/**
 * Estagio de seguranca obrigatorio para a saida do processBlock:
 * 1. Protecao contra NaN / Inf (sanitizacao amostra a amostra)
 * 2. Flush explicito de denormals (complementando ScopedNoDenormals)
 * 3. Filtro DC-blocker na saida
 * 4. Soft-clipper + Brickwall safety limiter estereo com teto configuravel
 */
class SafetyOutputStage
{
public:
    void prepare (double newSampleRate) noexcept
    {
        sampleRate = (newSampleRate > 8000.0 && std::isfinite (newSampleRate)) ? newSampleRate : 44100.0;
        const double attackTimeSec = 0.0002;  // 0.2 ms ataque ultra-rapido
        const double releaseTimeSec = 0.065;  // 65 ms liberacao musical
        attackCoeff = static_cast<float> (std::exp (-1.0 / (attackTimeSec * sampleRate)));
        releaseCoeff = static_cast<float> (std::exp (-1.0 / (releaseTimeSec * sampleRate)));

        // DC blocker ~15 Hz
        constexpr double twoPi = 6.28318530717958647692;
        dcCoeff = static_cast<float> (1.0 - (twoPi * 15.0 / sampleRate));
        dcCoeff = std::clamp (dcCoeff, 0.90f, 0.9995f);

        reset();
    }

    void reset() noexcept
    {
        envelope = 0.0f;
        dcPrevIn[0] = dcPrevIn[1] = 0.0f;
        dcPrevOut[0] = dcPrevOut[1] = 0.0f;
        lastGainReductionDb.store (0.0f, std::memory_order_relaxed);
        lastPeakLinear.store (0.0f, std::memory_order_relaxed);
        sanitizedFaultCount.store (0, std::memory_order_relaxed);
    }

    void setCeilingDb (float ceilingDb) noexcept
    {
        const float clampedDb = std::clamp (ceilingDb, -6.0f, -0.1f);
        ceilingLinear = std::pow (10.0f, clampedDb / 20.0f);
    }

    void setMode (LimiterMode newMode) noexcept
    {
        mode = newMode;
    }

    static inline float sanitizeSample (float x, uint64_t& faults) noexcept
    {
        if (! std::isfinite (x))
        {
            ++faults;
            return 0.0f;
        }
        // Flush subnormals / denormals explicitamente
        if (std::abs (x) < 1.0e-15f)
            return 0.0f;

        return x;
    }

    static inline float softClip (float x, float ceiling) noexcept
    {
        if (ceiling <= 1.0e-5f)
            return 0.0f;

        const float normalized = x / ceiling;
        // Regiao linear ate 70% do teto, transicao suave com tanh acima disso
        const float absVal = std::abs (normalized);
        if (absVal <= 0.70f)
            return x;

        const float sign = (normalized >= 0.0f) ? 1.0f : -1.0f;
        const float excess = absVal - 0.70f;
        const float compressed = 0.70f + 0.30f * std::tanh (excess / 0.30f);
        return sign * compressed * ceiling;
    }

    /**
     * Processa um bloco estereo (ou mono quando right == nullptr) in-place com garantia absoluta
     * de ausencia de NaN, Inf, denormals e picos acima do ceilingLinear.
     */
    void processBlock (float* left, float* right, int numSamples) noexcept
    {
        if (left == nullptr || numSamples <= 0)
            return;

        uint64_t blockFaults = 0;
        float blockPeak = 0.0f;
        float maxGrDb = 0.0f;
        const float safeCeiling = std::clamp (ceilingLinear, 0.1f, 0.995f);

        for (int i = 0; i < numSamples; ++i)
        {
            float l = sanitizeSample (left[i], blockFaults);
            float r = (right != nullptr) ? sanitizeSample (right[i], blockFaults) : l;

            // DC blocker em cada canal
            const float lDc = l - dcPrevIn[0] + dcCoeff * dcPrevOut[0];
            dcPrevIn[0] = l;
            dcPrevOut[0] = sanitizeSample (lDc, blockFaults);
            l = dcPrevOut[0];

            if (right != nullptr)
            {
                const float rDc = r - dcPrevIn[1] + dcCoeff * dcPrevOut[1];
                dcPrevIn[1] = r;
                dcPrevOut[1] = sanitizeSample (rDc, blockFaults);
                r = dcPrevOut[1];
            }
            else
            {
                r = l;
            }

            // Estagio de limitacao / saturacao segura
            float gain = 1.0f;
            if (mode == LimiterMode::LimiterAndSoftClip || mode == LimiterMode::BrickwallLimiter)
            {
                const float peak = std::max (std::abs (l), std::abs (r));
                if (peak > envelope)
                    envelope = attackCoeff * envelope + (1.0f - attackCoeff) * peak;
                else
                    envelope = releaseCoeff * envelope + (1.0f - releaseCoeff) * peak;

                if (envelope < 1.0e-15f || ! std::isfinite (envelope))
                    envelope = 0.0f;

                const float detector = std::max (peak, envelope);
                if (detector > safeCeiling)
                    gain = safeCeiling / detector;

                l *= gain;
                r *= gain;
            }

            if (mode == LimiterMode::LimiterAndSoftClip || mode == LimiterMode::SoftClipOnly)
            {
                l = softClip (l, safeCeiling);
                r = softClip (r, safeCeiling);
            }

            // Trava final absoluta (hard brickwall + sanitize)
            l = std::clamp (sanitizeSample (l, blockFaults), -safeCeiling, safeCeiling);
            r = std::clamp (sanitizeSample (r, blockFaults), -safeCeiling, safeCeiling);

            left[i] = l;
            if (right != nullptr)
                right[i] = r;

            const float outPeak = std::max (std::abs (l), std::abs (r));
            if (outPeak > blockPeak)
                blockPeak = outPeak;

            if (gain < 0.9999f)
            {
                const float grDb = -20.0f * std::log10 (std::max (gain, 1.0e-4f));
                if (grDb > maxGrDb)
                    maxGrDb = grDb;
            }
        }

        if (blockFaults > 0)
            sanitizedFaultCount.fetch_add (blockFaults, std::memory_order_relaxed);

        lastPeakLinear.store (blockPeak, std::memory_order_relaxed);
        lastGainReductionDb.store (maxGrDb, std::memory_order_relaxed);
    }

    float getGainReductionDb() const noexcept { return lastGainReductionDb.load (std::memory_order_relaxed); }
    float getPeakLinear() const noexcept { return lastPeakLinear.load (std::memory_order_relaxed); }
    uint64_t getSanitizedFaultCount() const noexcept { return sanitizedFaultCount.load (std::memory_order_relaxed); }
    float getCeilingLinear() const noexcept { return ceilingLinear; }

private:
    double sampleRate = 44100.0;
    float attackCoeff = 0.5f;
    float releaseCoeff = 0.999f;
    float dcCoeff = 0.997f;
    float ceilingLinear = 0.96605f; // -0.3 dBFS
    LimiterMode mode = LimiterMode::LimiterAndSoftClip;

    float envelope = 0.0f;
    float dcPrevIn[2] = { 0.0f, 0.0f };
    float dcPrevOut[2] = { 0.0f, 0.0f };

    std::atomic<float> lastGainReductionDb { 0.0f };
    std::atomic<float> lastPeakLinear { 0.0f };
    std::atomic<uint64_t> sanitizedFaultCount { 0 };
};

} // namespace resonanz::dsp
