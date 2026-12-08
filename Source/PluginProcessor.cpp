#include "PluginProcessor.h"
#include "PluginEditor.h"

static float pv(juce::AudioProcessorValueTreeState& s, const char* id) { return s.getRawParameterValue(id)->load(); }

juce::AudioProcessorValueTreeState::ParameterLayout ResonanzProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    p.push_back(std::make_unique<AudioParameterChoice>(ParameterID{"mode",1}, "Combinacao",
        StringArray{"1 Violino","1 Cello","1 Violino + 1 Cello","Varios Violinos"}, 0));
    p.push_back(std::make_unique<AudioParameterInt>(ParameterID{"ensCount",1}, "Num. Violinos", 2, 8, 4));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID{"ensDelay",1}, "Atraso (ms)", NormalisableRange<float>(0.f, 60.f, 0.1f), 12.f));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID{"ensDetune",1}, "Desafinacao (cents)", NormalisableRange<float>(0.f, 25.f, 0.1f), 6.f));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID{"spread",1}, "Abertura Estereo", 0.f, 1.f, 0.7f));
    p.push_back(std::make_unique<AudioParameterBool>(ParameterID{"celloOct",1}, "Cello Oitava Abaixo", true));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID{"pressure",1}, "Pressao do Arco", 0.f, 1.f, 0.55f));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID{"position",1}, "Posicao do Arco", NormalisableRange<float>(0.04f, 0.4f), 0.12f));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID{"bright",1}, "Brilho", 0.f, 1.f, 0.5f));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID{"vibRate",1}, "Vibrato Vel.", NormalisableRange<float>(0.5f, 9.f), 5.5f));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID{"vibDepth",1}, "Vibrato Prof.", 0.f, 1.f, 0.35f));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID{"attack",1}, "Ataque (s)", NormalisableRange<float>(0.005f, 1.5f, 0.f, 0.4f), 0.08f));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID{"release",1}, "Release (s)", NormalisableRange<float>(0.02f, 3.f, 0.f, 0.4f), 0.3f));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID{"gain",1}, "Volume (dB)", NormalisableRange<float>(-36.f, 12.f), -6.f));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID{"ceiling",1}, "Teto Limiter (dB)", NormalisableRange<float>(-12.f, 0.f), -0.3f));
    p.push_back(std::make_unique<AudioParameterBool>(ParameterID{"clip",1}, "Soft Clipper", true));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID{"reverbMix",1}, "Reverb Mix", NormalisableRange<float>(0.f, 0.65f), 0.f));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID{"reverbRoom",1}, "Reverb Room", NormalisableRange<float>(0.1f, 1.f), 0.45f));
    return { p.begin(), p.end() };
}

ResonanzProcessor::ResonanzProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMS", createLayout())
{
    for (int i = 0; i < 12; ++i) synth.addVoice(new StringVoice(apvts));
    synth.addSound(new StringSound());
}

void ResonanzProcessor::prepareToPlay(double sr, int)
{
    synth.setCurrentPlaybackSampleRate(sr);
    for (int i = 0; i < synth.getNumVoices(); ++i)
        if (auto* v = dynamic_cast<StringVoice*>(synth.getVoice(i))) v->prepare(sr);
    limiter.prepare(sr);
    outGain.reset(sr, 0.05);
    reverb.setSampleRate(sr);
    juce::Reverb::Parameters rp;
    rp.roomSize = pv(apvts, "reverbRoom");
    rp.damping = 0.42f;
    rp.wetLevel = pv(apvts, "reverbMix");
    rp.dryLevel = 1.0f - rp.wetLevel * 0.65f;
    rp.width = 1.0f;
    rp.freezeMode = 0.0f;
    reverb.setParameters(rp);
    reverb.reset();
}

void ResonanzProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    keyboardState.processNextMidiBuffer(midi, 0, buffer.getNumSamples(), true);
    synth.renderNextBlock(buffer, midi, 0, buffer.getNumSamples());

    // Reverb is fully bypassed at Mix = 0, preserving the original dry signal.
    juce::Reverb::Parameters rp;
    rp.roomSize = pv(apvts, "reverbRoom");
    rp.damping = 0.42f;
    rp.wetLevel = pv(apvts, "reverbMix");
    rp.dryLevel = 1.0f - rp.wetLevel * 0.65f;
    rp.width = 1.0f;
    rp.freezeMode = 0.0f;
    reverb.setParameters(rp);
    reverb.processStereo(buffer.getWritePointer(0), buffer.getWritePointer(1), buffer.getNumSamples());

    outGain.setTargetValue(juce::Decibels::decibelsToGain(pv(apvts, "gain")));
    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        const float g = outGain.getNextValue();
        for (int c = 0; c < buffer.getNumChannels(); ++c) buffer.getWritePointer(c)[i] *= g;
    }
    limiter.process(buffer.getArrayOfWritePointers(), buffer.getNumChannels(), buffer.getNumSamples(),
                    pv(apvts, "ceiling"), pv(apvts, "clip") > 0.5f);
}

void ResonanzProcessor::getStateInformation(juce::MemoryBlock& d)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary(*xml, d);
}
void ResonanzProcessor::setStateInformation(const void* data, int size)
{
    if (auto xml = getXmlFromBinary(data, size)) apvts.replaceState(juce::ValueTree::fromXml(*xml));
}
juce::AudioProcessorEditor* ResonanzProcessor::createEditor() { return new ResonanzEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ResonanzProcessor(); }

// ---------------- Voice ----------------
void StringVoice::updateParams()
{
    for (auto& p : players)
    {
        p.bowPressure = pv(apvts, "pressure"); p.bowPosition = pv(apvts, "position");
        p.brightness = pv(apvts, "bright"); p.vibRate = pv(apvts, "vibRate"); p.vibDepth = pv(apvts, "vibDepth");
        p.attack = pv(apvts, "attack"); p.rel = pv(apvts, "release");
    }
}

void StringVoice::startNote(int note, float vel, juce::SynthesiserSound*, int)
{
    const int mode = (int) pv(apvts, "mode");
    const double sr = getSampleRate();
    const float freq = (float) juce::MidiMessage::getMidiNoteInHertz(note);
    const float spread = pv(apvts, "spread");
    const float v = 0.4f + 0.6f * vel;
    for (auto& p : players) p.hardReset();
    updateParams();
    auto setPan = [this](int i, float pan) { // pan -1..1, equal power
        const float a = (pan + 1.f) * 0.25f * juce::MathConstants<float>::pi;
        panL[(size_t) i] = std::cos(a); panR[(size_t) i] = std::sin(a); };

    if (mode == 0 || mode == 1)
    {
        numPlayers = 1;
        players[0].setInstrument(mode == 0 ? rv::Instrument::Violin : rv::Instrument::Cello);
        players[0].start(freq, v, 0, 0); setPan(0, 0);
    }
    else if (mode == 2)
    {
        numPlayers = 2;
        const float cf = pv(apvts, "celloOct") > 0.5f ? freq * 0.5f : freq;
        players[0].setInstrument(rv::Instrument::Violin); players[0].start(freq, v, 0, 0);
        players[1].setInstrument(rv::Instrument::Cello);  players[1].start(cf, v, 0, 0);
        setPan(0, -0.4f * spread); setPan(1, 0.4f * spread);
    }
    else
    {
        numPlayers = juce::jlimit(2, maxPlayers, (int) pv(apvts, "ensCount"));
        const float dMs = pv(apvts, "ensDelay"), det = pv(apvts, "ensDetune");
        for (int i = 0; i < numPlayers; ++i)
        {
            players[(size_t) i].setInstrument(rv::Instrument::Violin);
            const float delaySamples = i == 0 ? 0.f : (float) (sr * 0.001 * dMs * (0.5 + rng.nextFloat()) * i / 1.5);
            const float cents = i == 0 ? 0.f : (rng.nextFloat() * 2.f - 1.f) * det;
            players[(size_t) i].start(freq, v * (0.85f + 0.15f * rng.nextFloat()), delaySamples, cents);
            setPan(i, spread * (numPlayers == 1 ? 0.f : (2.f * i / (numPlayers - 1) - 1.f)));
        }
    }
}

void StringVoice::stopNote(float, bool allowTail)
{
    if (!allowTail) { for (auto& p : players) p.hardReset(); clearCurrentNote(); return; }
    for (int i = 0; i < numPlayers; ++i) players[(size_t) i].release();
}

void StringVoice::renderNextBlock(juce::AudioBuffer<float>& out, int start, int num)
{
    if (!isVoiceActive()) return;
    updateParams();
    const float norm = 1.f / std::sqrt((float) numPlayers);
    auto* L = out.getWritePointer(0); auto* R = out.getNumChannels() > 1 ? out.getWritePointer(1) : nullptr;
    for (int s = start; s < start + num; ++s)
    {
        float l = 0, r = 0;
        for (int i = 0; i < numPlayers; ++i)
        {
            const float x = players[(size_t) i].tick() * norm;
            l += x * panL[(size_t) i]; r += x * panR[(size_t) i];
        }
        L[s] += l; if (R) R[s] += r;
    }
    bool any = false;
    for (int i = 0; i < numPlayers; ++i) any |= players[(size_t) i].active;
    if (!any) clearCurrentNote();
}
