#include "DSP/GuitarSynthEngine.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <vector>

using namespace resonanz::dsp;

static void check (bool condition, const char* message)
{
    if (! condition)
    {
        std::cerr << "[FAIL] " << message << "\n";
        std::exit (1);
    }
    std::cout << "[PASS] " << message << "\n";
}

int main()
{
    constexpr double kSampleRate = 48000.0;
    constexpr int kBlockSize = 256;

    // 1) Teste de protecao contra NaN, Inf e denormals + teto do SafetyOutputStage
    {
        SafetyOutputStage safety;
        safety.prepare (kSampleRate);
        safety.setCeilingDb (-0.5f);
        safety.setMode (LimiterMode::LimiterAndSoftClip);

        std::vector<float> left (kBlockSize, 0.0f);
        std::vector<float> right (kBlockSize, 0.0f);

        left[0] = std::numeric_limits<float>::quiet_NaN();
        left[1] = std::numeric_limits<float>::infinity();
        left[2] = -std::numeric_limits<float>::infinity();
        left[3] = 1.0e-38f; // denormal
        left[4] = -1.0e-40f; // denormal
        left[5] = 25.0f; // pico extremo
        left[6] = -30.0f; // pico extremo negativo
        right[5] = 18.0f;

        safety.processBlock (left.data(), right.data(), kBlockSize);

        const float ceiling = safety.getCeilingLinear();
        bool allFinite = true;
        bool noDenormals = true;
        bool withinCeiling = true;

        for (int i = 0; i < kBlockSize; ++i)
        {
            const float l = left[static_cast<std::size_t> (i)];
            const float r = right[static_cast<std::size_t> (i)];
            if (! std::isfinite (l) || ! std::isfinite (r))
                allFinite = false;
            if ((l != 0.0f && std::abs (l) < 1.0e-15f) || (r != 0.0f && std::abs (r) < 1.0e-15f))
                noDenormals = false;
            if (std::abs (l) > ceiling + 1.0e-5f || std::abs (r) > ceiling + 1.0e-5f)
                withinCeiling = false;
        }

        check (allFinite, "SafetyOutputStage elimina NaN e Inf completamente");
        check (noDenormals, "SafetyOutputStage zera amostras denormals (< 1e-15)");
        check (withinCeiling, "SafetyOutputStage respeita o teto brickwall mesmo com picos de +30x");
        check (safety.getSanitizedFaultCount() >= 3, "SafetyOutputStage contabiliza falhas NaN/Inf sanitizadas");
        check (safety.getGainReductionDb() > 1.0f, "SafetyOutputStage registra reducao de ganho do limiter");
    }

    // 2) Teste de sintese Physical Modeling (guitarra eletrica produz energia real e decai de forma estavel)
    {
        GuitarSynthEngine engine;
        engine.prepare (kSampleRate, kBlockSize);
        SynthParams params;
        params.performance.playMode = PlayMode::Poly;
        params.drive = 0.35f;
        params.limiterCeilingDb = -0.3f;

        engine.pushNoteOn (0, 52, 0.9f, params); // E3

        std::vector<float> left (kBlockSize, 0.0f);
        std::vector<float> right (kBlockSize, 0.0f);

        float maxPeak = 0.0f;
        bool allFinite = true;

        for (int b = 0; b < 40; ++b)
        {
            engine.renderBlock (left.data(), right.data(), kBlockSize, 120.0, params);
            for (int i = 0; i < kBlockSize; ++i)
            {
                if (! std::isfinite (left[static_cast<std::size_t> (i)]) || ! std::isfinite (right[static_cast<std::size_t> (i)]))
                    allFinite = false;
                maxPeak = std::max (maxPeak, std::abs (left[static_cast<std::size_t> (i)]));
            }
        }

        check (allFinite, "Physical modeling mantem estabilidade numerica sem NaN/Inf");
        check (maxPeak > 0.02f && maxPeak <= 0.97f, "Physical modeling gera sinal audivel dentro do teto de seguranca");
    }

    // 3) Teste do modo Strumming (acorde palhetado com atraso progressivo entre cordas)
    {
        StrumArpEngine strum;
        strum.prepare (kSampleRate);
        PerformanceParams perf;
        perf.playMode = PlayMode::Strum;
        perf.strumDirection = StrumDirection::Down;
        perf.strumSpeedMs = 30.0f;
        perf.strumHumanize = 0.0f;

        std::vector<TriggerEvent> events;
        strum.handleNoteOn (0, 52, 0.85f, perf, events); // E3
        strum.handleNoteOn (0, 59, 0.85f, perf, events); // B3
        strum.handleNoteOn (0, 64, 0.85f, perf, events); // E4

        std::vector<int> firedNotes;
        std::vector<int> firedTimes;
        int currentSample = 0;

        for (int b = 0; b < 35; ++b)
        {
            events.clear();
            strum.processBlockEvents (kBlockSize, 120.0, perf, events);
            for (const auto& ev : events)
            {
                if (ev.isNoteOn)
                {
                    firedNotes.push_back (ev.midiNote);
                    firedTimes.push_back (currentSample + ev.sampleOffset);
                }
            }
            currentSample += kBlockSize;
        }

        check (firedNotes.size() == 3, "Strumming dispara todas as 3 cordas do acorde");
        check (firedNotes[0] == 52 && firedNotes[1] == 59 && firedNotes[2] == 64, "Strumming Down ordena do grave para o agudo");
        check (firedTimes[1] > firedTimes[0] + 1000 && firedTimes[2] > firedTimes[1] + 1000, "Strumming aplica espacamento temporal entre as cordas");
    }

    // 4) Teste do modo Arpeggio (sincronizado ao BPM e respeitando padrao Up)
    {
        StrumArpEngine arp;
        arp.prepare (kSampleRate);
        PerformanceParams perf;
        perf.playMode = PlayMode::Arpeggio;
        perf.arpPattern = ArpPattern::Up;
        perf.arpRate = ArpRate::Sixteenth;
        perf.arpOctaves = 1;
        perf.arpGate = 0.5f;

        std::vector<TriggerEvent> events;
        arp.handleNoteOn (0, 57, 0.8f, perf, events); // A3
        arp.handleNoteOn (0, 60, 0.8f, perf, events); // C4
        arp.handleNoteOn (0, 64, 0.8f, perf, events); // E4

        std::vector<int> arpNotes;
        // 120 BPM, 1/16 = 0.125 s = 6000 samples por passo -> 100 blocos de 256 = ~25600 samples (~4 passos)
        for (int b = 0; b < 100; ++b)
        {
            events.clear();
            arp.processBlockEvents (kBlockSize, 120.0, perf, events);
            for (const auto& ev : events)
            {
                if (ev.isNoteOn)
                    arpNotes.push_back (ev.midiNote);
            }
        }

        check (arpNotes.size() >= 4, "Arpeggio dispara multiplos passos ritmicos sincronizados ao BPM");
        check (arpNotes[0] == 57 && arpNotes[1] == 60 && arpNotes[2] == 64 && arpNotes[3] == 57,
               "Arpeggio Up percorre notas em ordem ascendente e reinicia o ciclo");
    }

    // 5) Cordas da interface: uma nova palhetada substitui a nota anterior da mesma corda.
    {
        GuitarSynthEngine engine;
        engine.prepare (kSampleRate, kBlockSize);
        SynthParams params;
        engine.pushStringNoteOn (0, 0, 64, 0.85f, params);
        engine.pushStringNoteOn (0, 0, 65, 0.85f, params);
        engine.pushStringNoteOn (0, 1, 59, 0.85f, params);
        std::vector<float> left (kBlockSize, 0.0f);
        std::vector<float> right (kBlockSize, 0.0f);
        engine.renderBlock (left.data(), right.data(), kBlockSize, 120.0, params);
        check (engine.getActiveVoiceCount() == 2,
               "Interface reutiliza a voz da mesma corda e mantem as outras cordas ativas");

        engine.pushStringNoteOn (0, -1, 72, 0.85f, params);
        engine.renderBlock (left.data(), right.data(), kBlockSize, 120.0, params);
        check (engine.getActiveVoiceCount() == 3, "Teclado de piano dispara uma voz independente");
    }

    std::cout << "Todos os testes DSP do Resonanz Guitar passaram com sucesso.\n";
    return 0;
}
