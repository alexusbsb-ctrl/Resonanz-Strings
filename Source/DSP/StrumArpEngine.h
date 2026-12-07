#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace resonanz::dsp
{

enum class PlayMode : int
{
    Poly = 0,
    Strum = 1,
    Arpeggio = 2
};

enum class StrumDirection : int
{
    Down = 0,
    Up = 1,
    Alternate = 2
};

enum class ArpPattern : int
{
    Up = 0,
    Down = 1,
    UpDown = 2,
    Random = 3
};

enum class ArpRate : int
{
    Quarter = 0,       // 1/4
    Eighth = 1,        // 1/8
    EighthTriplet = 2, // 1/8T
    Sixteenth = 3,     // 1/16
    ThirtySecond = 4   // 1/32
};

struct PerformanceParams
{
    PlayMode playMode = PlayMode::Poly;

    // Strumming
    StrumDirection strumDirection = StrumDirection::Down;
    float strumSpeedMs = 26.0f;      // 5 ms .. 90 ms por corda
    float strumHumanize = 0.25f;     // 0.0 .. 1.0 micro-timing e dinamica

    // Arpeggio
    ArpPattern arpPattern = ArpPattern::Up;
    ArpRate arpRate = ArpRate::Sixteenth;
    int arpOctaves = 1;              // 1 .. 3
    float arpGate = 0.72f;           // 0.15 .. 1.0
};

struct TriggerEvent
{
    int sampleOffset = 0;
    int midiNote = 60;
    float velocity = 0.8f;
    bool isNoteOn = true;
    // 0..5 identifica uma corda tocada na interface; -1 mantem o fluxo MIDI normal.
    int stringIndex = -1;
};

/**
 * Motor MIDI de performance de guitarra:
 * - Modo Poly: repassa notas diretamente para o motor fisico
 * - Modo Strum: captura acordes numa janela curta (~16 ms) e palheta corda a corda
 *   com direcao Down / Up / Alternate, velocidade de strum e humanizacao realista
 * - Modo Arpeggio: gera padroes ritmicos sincronizados ao BPM da DAW
 */
class StrumArpEngine
{
public:
    void prepare (double newSampleRate) noexcept
    {
        sampleRate = (newSampleRate > 8000.0 && std::isfinite (newSampleRate)) ? newSampleRate : 44100.0;
        reset();
    }

    void reset() noexcept
    {
        heldNotes.clear();
        pendingStrumNotes.clear();
        scheduledEvents.clear();
        chordCaptureActive = false;
        chordCaptureRemaining = 0;
        alternateFlip = false;
        arpStepCounter = 0;
        arpSamplesUntilNextStep = 0;
        arpCurrentNote = -1;
        arpGateRemaining = 0;
        rngState = 0x51A7F3C1u;
    }

    void syncMode (PlayMode currentMode, std::vector<TriggerEvent>& outEvents)
    {
        if (currentMode == lastMode)
            return;

        scheduledEvents.clear();
        pendingStrumNotes.clear();
        chordCaptureActive = false;
        chordCaptureRemaining = 0;
        if (arpCurrentNote >= 0)
        {
            outEvents.push_back ({ 0, arpCurrentNote, 0.0f, false });
            arpCurrentNote = -1;
            arpGateRemaining = 0;
        }
        lastMode = currentMode;
    }

    void handleNoteOn (int sampleOffset, int midiNote, float velocity, const PerformanceParams& params, std::vector<TriggerEvent>& outEvents)
    {
        syncMode (params.playMode, outEvents);
        const float vel = std::clamp (velocity, 0.05f, 1.0f);

        // Registra nota segurada (mantendo lista unica ordenada)
        auto it = std::find_if (heldNotes.begin(), heldNotes.end(), [midiNote] (const HeldNote& n) { return n.note == midiNote; });
        if (it == heldNotes.end())
            heldNotes.push_back ({ midiNote, vel });
        else
            it->velocity = vel;

        std::sort (heldNotes.begin(), heldNotes.end(), [] (const HeldNote& a, const HeldNote& b) { return a.note < b.note; });

        if (params.playMode == PlayMode::Poly)
        {
            outEvents.push_back ({ sampleOffset, midiNote, vel, true });
            return;
        }

        if (params.playMode == PlayMode::Strum)
        {
            // Adiciona a fila de captura de acorde para palhetar junto
            auto pit = std::find_if (pendingStrumNotes.begin(), pendingStrumNotes.end(), [midiNote] (const HeldNote& n) { return n.note == midiNote; });
            if (pit == pendingStrumNotes.end())
                pendingStrumNotes.push_back ({ midiNote, vel });
            else
                pit->velocity = vel;

            if (! chordCaptureActive)
            {
                chordCaptureActive = true;
                // Janela de 14 ms para agrupar notas simultaneas do acorde MIDI
                chordCaptureRemaining = static_cast<int> (std::round (0.014 * sampleRate));
            }
            return;
        }

        // Modo Arpeggio: se for a primeira nota do acorde, dispara imediatamente no sampleOffset
        if (heldNotes.size() == 1)
        {
            arpStepCounter = 0;
            arpSamplesUntilNextStep = sampleOffset;
        }
    }

    void handleNoteOff (int sampleOffset, int midiNote, const PerformanceParams& params, std::vector<TriggerEvent>& outEvents)
    {
        syncMode (params.playMode, outEvents);
        heldNotes.erase (
            std::remove_if (heldNotes.begin(), heldNotes.end(), [midiNote] (const HeldNote& n) { return n.note == midiNote; }),
            heldNotes.end());

        if (params.playMode == PlayMode::Poly || params.playMode == PlayMode::Strum)
        {
            outEvents.push_back ({ sampleOffset, midiNote, 0.0f, false });
            return;
        }

        // Modo Arpeggio: se todas as notas foram soltas, encerra a nota ativa do arpeggio
        if (heldNotes.empty() && arpCurrentNote >= 0)
        {
            outEvents.push_back ({ sampleOffset, arpCurrentNote, 0.0f, false });
            arpCurrentNote = -1;
            arpGateRemaining = 0;
        }
    }

    void processBlockEvents (int numSamples, double bpm, const PerformanceParams& params, std::vector<TriggerEvent>& outEvents)
    {
        if (numSamples <= 0)
            return;

        syncMode (params.playMode, outEvents);

        // 1) Modo Strumming: fecha janela de captura e agenda palhetada corda a corda
        if (params.playMode == PlayMode::Strum)
        {
            if (chordCaptureActive)
            {
                if (chordCaptureRemaining <= numSamples)
                {
                    const int fireOffset = std::clamp (chordCaptureRemaining, 0, numSamples - 1);
                    scheduleStrumChord (fireOffset, params);
                    chordCaptureActive = false;
                    chordCaptureRemaining = 0;
                }
                else
                {
                    chordCaptureRemaining -= numSamples;
                }
            }

            // Emite eventos agendados cuja contagem cai dentro deste bloco
            auto it = scheduledEvents.begin();
            while (it != scheduledEvents.end())
            {
                if (it->samplesRemaining < numSamples)
                {
                    outEvents.push_back ({ std::max (0, it->samplesRemaining), it->midiNote, it->velocity, true });
                    it = scheduledEvents.erase (it);
                }
                else
                {
                    it->samplesRemaining -= numSamples;
                    ++it;
                }
            }
            return;
        }

        // 2) Modo Arpeggio: relogio sincronizado ao BPM da DAW
        if (params.playMode == PlayMode::Arpeggio)
        {
            const double safeBpm = (std::isfinite (bpm) && bpm >= 25.0 && bpm <= 300.0) ? bpm : 120.0;
            const double beatsPerStep = getBeatsPerStep (params.arpRate);
            const int stepSamples = std::max (64, static_cast<int> (std::round ((60.0 / safeBpm) * beatsPerStep * sampleRate)));
            const int gateSamples = std::max (32, static_cast<int> (std::round (stepSamples * std::clamp (params.arpGate, 0.15f, 0.98f))));

            for (int sample = 0; sample < numSamples; ++sample)
            {
                if (arpCurrentNote >= 0 && arpGateRemaining > 0)
                {
                    --arpGateRemaining;
                    if (arpGateRemaining == 0)
                    {
                        outEvents.push_back ({ sample, arpCurrentNote, 0.0f, false });
                        arpCurrentNote = -1;
                    }
                }

                if (heldNotes.empty())
                    continue;

                if (arpSamplesUntilNextStep <= 0)
                {
                    if (arpCurrentNote >= 0)
                    {
                        outEvents.push_back ({ sample, arpCurrentNote, 0.0f, false });
                        arpCurrentNote = -1;
                    }

                    const HeldNote next = pickNextArpNote (params);
                    outEvents.push_back ({ sample, next.note, next.velocity, true });
                    arpCurrentNote = next.note;
                    arpGateRemaining = gateSamples;
                    arpSamplesUntilNextStep = stepSamples;
                }
                --arpSamplesUntilNextStep;
            }
        }
    }

private:
    struct HeldNote
    {
        int note = 60;
        float velocity = 0.8f;
    };

    struct ScheduledStrumNote
    {
        int samplesRemaining = 0;
        int midiNote = 60;
        float velocity = 0.8f;
    };

    float nextUnitRandom() noexcept
    {
        rngState ^= rngState << 13;
        rngState ^= rngState >> 17;
        rngState ^= rngState << 5;
        return static_cast<float> (rngState & 0x00FFFFFFu) / 16777216.0f;
    }

    static double getBeatsPerStep (ArpRate rate) noexcept
    {
        switch (rate)
        {
            case ArpRate::Quarter:       return 1.0;
            case ArpRate::Eighth:        return 0.5;
            case ArpRate::EighthTriplet: return 1.0 / 3.0;
            case ArpRate::Sixteenth:     return 0.25;
            case ArpRate::ThirtySecond:  return 0.125;
        }
        return 0.25;
    }

    void scheduleStrumChord (int baseOffset, const PerformanceParams& params)
    {
        if (pendingStrumNotes.empty())
            return;

        // Ordena do grave para o agudo (cordas 6 -> 1)
        std::sort (pendingStrumNotes.begin(), pendingStrumNotes.end(), [] (const HeldNote& a, const HeldNote& b) { return a.note < b.note; });

        bool upstroke = false;
        if (params.strumDirection == StrumDirection::Up)
            upstroke = true;
        else if (params.strumDirection == StrumDirection::Alternate)
        {
            upstroke = alternateFlip;
            alternateFlip = ! alternateFlip;
        }

        if (upstroke)
            std::reverse (pendingStrumNotes.begin(), pendingStrumNotes.end());

        const float speedMs = std::clamp (params.strumSpeedMs, 4.0f, 95.0f);
        const float spacingSamples = (speedMs * 0.001f) * static_cast<float> (sampleRate);
        const float humanize = std::clamp (params.strumHumanize, 0.0f, 1.0f);

        for (std::size_t idx = 0; idx < pendingStrumNotes.size(); ++idx)
        {
            const float jitter = (idx == 0) ? 0.0f : (nextUnitRandom() - 0.5f) * 0.28f * humanize * spacingSamples;
            const int delay = baseOffset + std::max (0, static_cast<int> (std::round (static_cast<float> (idx) * spacingSamples + jitter)));

            // Contorno natural: palhetada para baixo enfatiza levemente os graves; para cima, os agudos
            const float contour = 1.0f - 0.05f * static_cast<float> (idx);
            const float velJitter = 1.0f + (nextUnitRandom() - 0.5f) * 0.16f * humanize;
            const float finalVel = std::clamp (pendingStrumNotes[idx].velocity * contour * velJitter, 0.10f, 1.0f);

            scheduledEvents.push_back ({ delay, pendingStrumNotes[idx].note, finalVel });
        }

        pendingStrumNotes.clear();
    }

    HeldNote pickNextArpNote (const PerformanceParams& params) noexcept
    {
        const int octaves = std::clamp (params.arpOctaves, 1, 3);
        const int baseCount = static_cast<int> (heldNotes.size());
        const int totalNotes = baseCount * octaves;

        auto getExpandedNote = [this, baseCount] (int index) noexcept -> HeldNote
        {
            const int oct = index / baseCount;
            const int idx = index % baseCount;
            const HeldNote& src = heldNotes[static_cast<std::size_t> (idx)];
            return { std::clamp (src.note + oct * 12, 24, 108), src.velocity };
        };

        int chosenIndex = 0;
        switch (params.arpPattern)
        {
            case ArpPattern::Up:
                chosenIndex = arpStepCounter % totalNotes;
                break;

            case ArpPattern::Down:
                chosenIndex = (totalNotes - 1) - (arpStepCounter % totalNotes);
                break;

            case ArpPattern::UpDown:
            {
                if (totalNotes <= 1)
                {
                    chosenIndex = 0;
                }
                else
                {
                    const int cycle = (totalNotes * 2) - 2;
                    const int pos = arpStepCounter % cycle;
                    chosenIndex = (pos < totalNotes) ? pos : (cycle - pos);
                }
                break;
            }

            case ArpPattern::Random:
                chosenIndex = static_cast<int> (nextUnitRandom() * static_cast<float> (totalNotes)) % totalNotes;
                break;
        }

        ++arpStepCounter;
        return getExpandedNote (chosenIndex);
    }

    double sampleRate = 44100.0;
    PlayMode lastMode = PlayMode::Poly;

    std::vector<HeldNote> heldNotes;
    std::vector<HeldNote> pendingStrumNotes;
    std::vector<ScheduledStrumNote> scheduledEvents;

    bool chordCaptureActive = false;
    int chordCaptureRemaining = 0;
    bool alternateFlip = false;

    int arpStepCounter = 0;
    int arpSamplesUntilNextStep = 0;
    int arpCurrentNote = -1;
    int arpGateRemaining = 0;

    uint32_t rngState = 0x51A7F3C1u;
};

} // namespace resonanz::dsp
