#include "PluginProcessor.h"
#include <iostream>
#include <limits>
#include <stdexcept>

void require(bool condition, const char* message) { if (!condition) throw std::runtime_error(message); }
int main() {
    juce::ScopedJuceInitialiser_GUI initialise;
    try {
        auto processor = std::make_unique<ResonanzStringsProcessor>();
        processor->setPlayConfigDetails(0, 2, 48000.0, 256);
        processor->prepareToPlay(48000.0, 256);
        juce::AudioBuffer<float> audio(2, 256);
        juce::MidiBuffer midi;
        midi.addEvent(juce::MidiMessage::noteOn(1, 69, 0.9f), 128);
        processor->processBlock(audio, midi);
        for (int i = 0; i < 128; ++i) require(audio.getSample(0, i) == 0, "MIDI note must not sound before its sample timestamp");
        double energy = 0;
        for (int block = 0; block < 100; ++block) {
            midi.clear(); processor->processBlock(audio, midi);
            for (int c = 0; c < 2; ++c) for (int i = 0; i < 256; ++i) {
                const float x = audio.getSample(c, i);
                require(std::isfinite(x), "processBlock must return finite audio");
                require(std::fpclassify(x) != FP_SUBNORMAL, "processBlock must remove denormals");
                require(std::abs(x) <= resonanz::OutputSafety::ceiling, "processBlock must enforce -1 dBFS ceiling");
                energy += x * x;
            }
        }
        require(energy > 0.01, "MIDI instrument must produce audio through processBlock");
        auto* pressure = processor->parameters.getParameter("pressure");
        require(pressure != nullptr, "Pressure parameter must exist");
        pressure->setValueNotifyingHost(pressure->convertTo0to1(0.81f));
        juce::MemoryBlock state; processor->getStateInformation(state);
        auto restored = std::make_unique<ResonanzStringsProcessor>();
        restored->setStateInformation(state.getData(), static_cast<int>(state.getSize()));
        require(std::abs(restored->parameters.getRawParameterValue("pressure")->load() - 0.81f) < 0.001f, "Changed pressure 0.81 must round-trip");
        processor->parameters.getRawParameterValue("pressure")->store(std::numeric_limits<float>::quiet_NaN());
        processor->parameters.getRawParameterValue("output")->store(std::numeric_limits<float>::infinity());
        processor->processBlock(audio, midi);
        for (int c = 0; c < 2; ++c) for (int i = 0; i < 256; ++i)
            require(std::isfinite(audio.getSample(c, i)) && std::abs(audio.getSample(c, i)) <= resonanz::OutputSafety::ceiling, "Invalid automation must not poison processBlock output");
        midi.addEvent(juce::MidiMessage::allSoundOff(1), 0);
        processor->processBlock(audio, midi);
        require(audio.getMagnitude(0, audio.getNumSamples()) == 0, "All sound off must silence the output immediately");
        processor->releaseResources();
        std::cout << "PASS: actual processBlock MIDI timing, audible sound, safety, state and panic\n";
        return 0;
    } catch (const std::exception& e) { std::cerr << "FAIL: " << e.what() << '\n'; return 1; }
}
