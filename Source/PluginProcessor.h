#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "DSP/GuitarSynthEngine.h"

#include <array>

class ResonanzGuitarAudioProcessor final : public juce::AudioProcessor
{
public:
    ResonanzGuitarAudioProcessor();
    ~ResonanzGuitarAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Resonanz Guitar"; }

    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }

    // Chamado apenas pela thread da interface; processBlock consome a fila lock-free.
    void queueUiNote (int stringIndex, int midiNote, float velocity) noexcept;

    float getOutputPeakLinear() const noexcept { return engine.getSafetyStage().getPeakLinear(); }
    float getLimiterGainReductionDb() const noexcept { return engine.getSafetyStage().getGainReductionDb(); }
    uint64_t getSanitizedFaultCount() const noexcept { return engine.getSafetyStage().getSanitizedFaultCount(); }
    int getActiveVoiceCount() const noexcept { return engine.getActiveVoiceCount(); }

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    resonanz::dsp::SynthParams readParameters() const noexcept;

    struct UiNoteEvent
    {
        int stringIndex = -1;
        int midiNote = 60;
        float velocity = 0.8f;
    };

    juce::AudioProcessorValueTreeState apvts;
    resonanz::dsp::GuitarSynthEngine engine;
    juce::AbstractFifo uiNoteFifo { 256 };
    std::array<UiNoteEvent, 256> uiNoteEvents {};

    // Ponteiros atomicos rapidos para leitura lock-free no processBlock
    std::atomic<float>* pickPosParam = nullptr;
    std::atomic<float>* pickupPosParam = nullptr;
    std::atomic<float>* brightnessParam = nullptr;
    std::atomic<float>* dampingParam = nullptr;
    std::atomic<float>* sustainParam = nullptr;
    std::atomic<float>* stiffnessParam = nullptr;
    std::atomic<float>* palmMuteParam = nullptr;
    std::atomic<float>* driveParam = nullptr;
    std::atomic<float>* toneParam = nullptr;

    std::atomic<float>* playModeParam = nullptr;
    std::atomic<float>* strumDirParam = nullptr;
    std::atomic<float>* strumSpeedParam = nullptr;
    std::atomic<float>* strumHumanizeParam = nullptr;
    std::atomic<float>* arpPatternParam = nullptr;
    std::atomic<float>* arpRateParam = nullptr;
    std::atomic<float>* arpOctavesParam = nullptr;
    std::atomic<float>* arpGateParam = nullptr;

    std::atomic<float>* outputGainParam = nullptr;
    std::atomic<float>* limiterCeilingParam = nullptr;
    std::atomic<float>* limiterModeParam = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ResonanzGuitarAudioProcessor)
};
