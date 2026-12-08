#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "BowedString.h"
#include "SafetyLimiter.h"

class ResonanzProcessor;

class StringSound : public juce::SynthesiserSound
{
public:
    bool appliesToNote(int) override { return true; }
    bool appliesToChannel(int) override { return true; }
};

class StringVoice : public juce::SynthesiserVoice
{
public:
    static constexpr int maxPlayers = 8;
    explicit StringVoice(juce::AudioProcessorValueTreeState& s) : apvts(s) {}
    bool canPlaySound(juce::SynthesiserSound* s) override { return dynamic_cast<StringSound*>(s) != nullptr; }
    void startNote(int note, float vel, juce::SynthesiserSound*, int) override;
    void stopNote(float, bool allowTail) override;
    void pitchWheelMoved(int) override {}
    void controllerMoved(int, int) override {}
    void renderNextBlock(juce::AudioBuffer<float>&, int start, int num) override;
    void prepare(double sr) { for (auto& p : players) p.prepare(sr); }
private:
    juce::AudioProcessorValueTreeState& apvts;
    std::array<rv::BowedString, maxPlayers> players;
    std::array<float, maxPlayers> panL {}, panR {};
    int numPlayers = 1;
    juce::Random rng;
    void updateParams();
};

class ResonanzProcessor : public juce::AudioProcessor
{
public:
    ResonanzProcessor();
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& l) const override
    { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Resonanz Violin"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
private:
    juce::Synthesiser synth;
    rv::SafetyLimiter limiter;
    juce::Reverb reverb;
    juce::SmoothedValue<float> outGain;
};
