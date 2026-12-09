#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "StringEngine.h"
#include "OutputSafety.h"

class ResonanzProcessor final : public juce::AudioProcessor {
public:
    ResonanzProcessor();
    const juce::String getName() const override { return "Resonanz Strings"; }
    void prepareToPlay(double sampleRate, int maximumBlockSize) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.3; }
    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    juce::AudioProcessorValueTreeState parameters;
    juce::MidiKeyboardState keyboardState;
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout makeParameters();
    void handleMidi(const juce::MidiMessage&);
    void render(juce::AudioBuffer<float>&, int first, int count);
    resonanz::StringEngine engine;
    resonanz::OutputSafety safety;
    juce::SmoothedValue<float> outputGain;
    std::array<std::atomic<float>*, 7> values{};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ResonanzProcessor)
};
