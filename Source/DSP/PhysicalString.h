#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace resonanz::dsp
{

struct StringParams
{
    float pickPosition = 0.22f;    // 0.08 (ponte/brilhante) .. 0.48 (braco/quente)
    float pickupPosition = 0.14f;  // 0.08 (bridge) .. 0.28 (neck)
    float brightness = 0.65f;      // 0.0 .. 1.0 (dureza da palheta / brilho harmonico)
    float damping = 0.35f;         // 0.0 .. 1.0 (amortecimento das agudas na corda)
    float sustain = 0.72f;         // 0.0 .. 1.0 (tempo de sustentacao)
    float stiffness = 0.18f;       // 0.0 .. 1.0 (rigidez/inarmonicidade de corda de aco)
    float palmMute = 0.0f;         // 0.0 .. 1.0 (abafamento de palma)
};

/**
 * Modelo fisico de corda de guitarra eletrica (Digital Waveguide / Karplus-Strong estendido).
 * - Linha de atraso fracionaria com interpolacao linear + compensacao de fase
 * - Excitacao de palheta com comb filter dependente da posicao de palhetada
 * - Filtro de amortecimento no loop invariante a taxa de amostragem
 * - Filtro allpass de dispersao para rigidez metalica das cordas de aco
 * - Captacao magnetica (comb filter na posicao do captador + ressonancia de bobina)
 */
class PhysicalString
{
public:
    void prepare (double newSampleRate)
    {
        sampleRate = (newSampleRate > 8000.0 && std::isfinite (newSampleRate)) ? newSampleRate : 44100.0;
        // Suporta ate ~28 Hz (abaixo de B0 / drop tunings) com folga
        const std::size_t maxDelaySamples = static_cast<std::size_t> (std::ceil (sampleRate / 25.0)) + 16;
        delayLine.assign (maxDelaySamples, 0.0f);
        reset();
    }

    void reset() noexcept
    {
        std::fill (delayLine.begin(), delayLine.end(), 0.0f);
        writeIndex = 0;
        active = false;
        noteHeld = false;
        midiNote = -1;
        ageSamples = 0;
        lpState = 0.0f;
        apPrevIn = 0.0f;
        apPrevOut = 0.0f;
        dcPrevIn = 0.0f;
        dcPrevOut = 0.0f;
        coilZ1 = 0.0f;
        coilZ2 = 0.0f;
        energyEstimate = 0.0f;
        releaseGain = 1.0f;
        baseFrequencyHz = 110.0f;
        currentPitchRatio = 1.0f;
    }

    void trigger (int noteNumber, float velocity, const StringParams& params, uint32_t seedOffset) noexcept
    {
        if (delayLine.empty())
            return;

        midiNote = noteNumber;
        noteHeld = true;
        active = true;
        ageSamples = 0;
        releaseGain = 1.0f;
        lpState = 0.0f;
        apPrevIn = 0.0f;
        apPrevOut = 0.0f;
        dcPrevIn = 0.0f;
        dcPrevOut = 0.0f;
        coilZ1 = 0.0f;
        coilZ2 = 0.0f;

        baseFrequencyHz = 440.0f * std::pow (2.0f, (static_cast<float> (noteNumber) - 69.0f) / 12.0f);
        baseFrequencyHz = std::clamp (baseFrequencyHz, 35.0f, 2600.0f);

        const float clampedVel = std::clamp (velocity, 0.08f, 1.0f);
        const float periodSamples = static_cast<float> (sampleRate) / (baseFrequencyHz * currentPitchRatio);
        const int fillLen = std::clamp (static_cast<int> (std::ceil (periodSamples)), 8, static_cast<int> (delayLine.size()) - 4);

        // PRNG deterministico e livre de alocacao para o transiente da palheta
        uint32_t rng = 2166136261u ^ (static_cast<uint32_t> (noteNumber) * 16777619u) ^ (seedOffset * 747796405u + 2891336453u);
        auto nextNoise = [&rng]() noexcept -> float
        {
            rng ^= rng << 13;
            rng ^= rng >> 17;
            rng ^= rng << 5;
            return (static_cast<float> (rng & 0x00FFFFFFu) / 8388608.0f) - 1.0f;
        };

        // Cria ruido filtrado da palhetada com suavizacao dependente de brightness & velocity
        const float pickBright = std::clamp (0.20f + 0.72f * params.brightness * (0.45f + 0.55f * clampedVel), 0.12f, 0.96f);
        const int pickCombDelay = std::max (1, static_cast<int> (std::round (periodSamples * std::clamp (params.pickPosition, 0.06f, 0.48f))));

        // Buffer temporario pequeno no proprio delayLine para excitacao + comb de palheta
        std::fill (delayLine.begin(), delayLine.end(), 0.0f);
        writeIndex = 0;

        float pickLp = 0.0f;
        float dcSum = 0.0f;
        for (int i = 0; i < fillLen; ++i)
        {
            const float white = nextNoise();
            // Leve impulso triangular na ponta do ataque para estalo de palheta
            const float env = std::sin (3.14159265f * static_cast<float> (i) / static_cast<float> (fillLen));
            const float raw = white * (0.75f + 0.25f * env);
            pickLp = pickLp + pickBright * (raw - pickLp);
            delayLine[static_cast<std::size_t> (i)] = pickLp;
            dcSum += pickLp;
        }

        // Remove DC da excitacao inicial
        const float dcMean = dcSum / static_cast<float> (fillLen);
        for (int i = 0; i < fillLen; ++i)
            delayLine[static_cast<std::size_t> (i)] -= dcMean;

        // Aplica comb filter da posicao da palheta (y[n] = x[n] - x[n - pickCombDelay])
        // em ordem reversa para nao sobrescrever amostras ainda necessarias
        const float ampScale = 0.55f * std::pow (clampedVel, 0.85f);
        for (int i = fillLen - 1; i >= 0; --i)
        {
            const float delayed = (i >= pickCombDelay) ? delayLine[static_cast<std::size_t> (i - pickCombDelay)] : 0.0f;
            delayLine[static_cast<std::size_t> (i)] = (delayLine[static_cast<std::size_t> (i)] - 0.82f * delayed) * ampScale;
        }

        writeIndex = static_cast<std::size_t> (fillLen) % delayLine.size();
        energyEstimate = ampScale;

        updateCoilFilter (params);
    }

    void release() noexcept
    {
        noteHeld = false;
    }

    void setPitchBendRatio (float ratio) noexcept
    {
        currentPitchRatio = std::clamp (ratio, 0.5f, 2.0f);
    }

    float processSample (const StringParams& params) noexcept
    {
        if (! active || delayLine.empty())
            return 0.0f;

        ++ageSamples;

        const float freq = std::clamp (baseFrequencyHz * currentPitchRatio, 35.0f, 3200.0f);
        const float totalDelay = std::clamp (static_cast<float> (sampleRate) / freq, 4.0f, static_cast<float> (delayLine.size()) - 3.0f);

        // Compensa pequeno atraso de fase do filtro LP no loop (~0.5 amostra)
        const float effectiveDelay = std::max (2.5f, totalDelay - 0.5f);
        const float delayed = readDelayFractional (effectiveDelay);

        // Captador magnetico: leitura em segundo ponto da corda formando comb filter caracteristico
        const float pickupTapDelay = std::clamp (effectiveDelay * std::clamp (params.pickupPosition, 0.06f, 0.35f), 1.5f, effectiveDelay - 1.0f);
        const float pickupDiff = delayed - 0.72f * readDelayFractional (pickupTapDelay);

        // Coeficiente de amortecimento dependente da frequencia e invariante ao sample rate
        // Cordas agudas decaem naturalmente mais rapido que graves
        const float baseDecaySec = 0.65f + 4.8f * std::clamp (params.sustain, 0.0f, 1.0f);
        const float palmFactor = 1.0f - 0.86f * std::clamp (params.palmMute, 0.0f, 1.0f);
        const float noteDecaySec = std::max (0.045f, baseDecaySec * palmFactor * std::pow (110.0f / freq, 0.35f));

        // Ganho por ciclo para decair -60 dB em noteDecaySec: g = 10^(-3 / (freq * T60))
        float loopGain = std::pow (10.0f, -3.0f / std::max (1.0f, freq * noteDecaySec));
        if (! noteHeld)
        {
            // Amortecimento natural ao soltar o traste
            releaseGain *= static_cast<float> (std::exp (-1.0 / (0.085 * sampleRate)));
            loopGain *= (0.94f + 0.055f * releaseGain);
        }
        loopGain = std::clamp (loopGain, 0.70f, 0.9992f);

        // Filtro LP de 1 polo no loop (damping de harmonicos altos)
        const float dampAmt = std::clamp (params.damping + 0.45f * params.palmMute, 0.02f, 0.92f);
        const float lpAlpha = std::clamp (0.88f - 0.72f * dampAmt, 0.08f, 0.92f);
        lpState = lpState + lpAlpha * (delayed - lpState);
        if (std::abs (lpState) < 1.0e-15f || ! std::isfinite (lpState))
            lpState = 0.0f;

        // Filtro allpass de 1a ordem para dispersao/rigidez metalica das cordas de aco
        const float stiffnessCoeff = std::clamp (params.stiffness * 0.42f, 0.0f, 0.45f);
        const float apOut = stiffnessCoeff * (lpState - apPrevOut) + apPrevIn;
        apPrevIn = lpState;
        apPrevOut = (std::abs (apOut) < 1.0e-15f || ! std::isfinite (apOut)) ? 0.0f : apOut;

        // DC blocker interno no waveguide
        const float dcOut = apPrevOut - dcPrevIn + 0.996f * dcPrevOut;
        dcPrevIn = apPrevOut;
        dcPrevOut = (std::abs (dcOut) < 1.0e-15f || ! std::isfinite (dcOut)) ? 0.0f : dcOut;

        // Realimentacao estavel (clamping de seguranca interno na linha de atraso)
        const float feedbackSample = std::clamp (dcPrevOut * loopGain, -4.0f, 4.0f);
        delayLine[writeIndex] = feedbackSample;
        writeIndex = (writeIndex + 1) % delayLine.size();

        // Ressonancia de bobina do captador magnetico (biquad lowpass com leve pico)
        const float out = processCoilFilter (pickupDiff);

        // Rastreia energia para desligar voz silenciosa e economizar CPU
        energyEstimate = 0.997f * energyEstimate + 0.003f * std::abs (out);
        if (ageSamples > static_cast<uint64_t> (sampleRate * 0.05) && energyEstimate < 1.0e-5f)
        {
            active = false;
            return 0.0f;
        }

        return out;
    }

    bool isActive() const noexcept { return active; }
    bool isHeld() const noexcept { return noteHeld; }
    int getMidiNote() const noexcept { return midiNote; }
    uint64_t getAgeSamples() const noexcept { return ageSamples; }

private:
    float readDelayFractional (float delaySamples) const noexcept
    {
        const std::size_t size = delayLine.size();
        float readPos = static_cast<float> (writeIndex) - delaySamples;
        while (readPos < 0.0f)
            readPos += static_cast<float> (size);

        const std::size_t idx0 = static_cast<std::size_t> (readPos) % size;
        const std::size_t idx1 = (idx0 + 1) % size;
        const float frac = readPos - std::floor (readPos);
        return delayLine[idx0] + frac * (delayLine[idx1] - delayLine[idx0]);
    }

    void updateCoilFilter (const StringParams& params) noexcept
    {
        // Captador da ponte soa mais brilhante (~4.4 kHz), braco mais encorpado (~2.7 kHz)
        const float normPos = std::clamp ((params.pickupPosition - 0.08f) / 0.20f, 0.0f, 1.0f);
        const float cutoffHz = std::clamp (4500.0f - normPos * 1800.0f + params.brightness * 900.0f, 1600.0f, static_cast<float> (sampleRate * 0.38));
        const float q = 1.45f; // leve pico magnetico caracteristico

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

    float processCoilFilter (float x) noexcept
    {
        const float y = b0 * x + coilZ1;
        coilZ1 = b1 * x - a1 * y + coilZ2;
        coilZ2 = b2 * x - a2 * y;

        if (! std::isfinite (y) || std::abs (y) < 1.0e-15f)
        {
            coilZ1 = 0.0f;
            coilZ2 = 0.0f;
            return 0.0f;
        }
        return y;
    }

    double sampleRate = 44100.0;
    std::vector<float> delayLine;
    std::size_t writeIndex = 0;

    bool active = false;
    bool noteHeld = false;
    int midiNote = -1;
    uint64_t ageSamples = 0;
    float baseFrequencyHz = 110.0f;
    float currentPitchRatio = 1.0f;
    float releaseGain = 1.0f;
    float energyEstimate = 0.0f;

    float lpState = 0.0f;
    float apPrevIn = 0.0f;
    float apPrevOut = 0.0f;
    float dcPrevIn = 0.0f;
    float dcPrevOut = 0.0f;

    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
    float coilZ1 = 0.0f, coilZ2 = 0.0f;
};

} // namespace resonanz::dsp
