#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <memory>
#include <cmath>
#include <algorithm>
#include "ViolinModel.h"
#include "OutputSafety.h"

class ResonanzStringsProcessor final : public juce::AudioProcessor {
public:
    ResonanzStringsProcessor();
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Resonanz Strings"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }
    int getNumPrograms() override { return resonanz::instrumentCount; }
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String&) override {}
    // Writes one .vstpreset per instrument into Documents/VST3 Presets so the DAW browser lists them.
    int exportDawPresets(juce::File& folder);
    static juce::File dawPresetFolder();
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    juce::AudioProcessorValueTreeState parameters;
    juce::MidiKeyboardState keyboard;
    std::atomic<float> outputPeak { 0.0f };
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout makeParameters();
    juce::MemoryBlock presetState(int index);
    void installDawPresetsIfMissing();
    void handleMidi(const juce::MidiMessage&) noexcept;
    resonanz::ViolinModel model;
    resonanz::OutputSafety safety;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> gain;
    std::array<std::atomic<float>*, 7> values {};
    std::atomic<float>* instrumentValue = nullptr;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ResonanzStringsProcessor)
};
