#include "PluginProcessor.h"
#include "PluginEditor.h"

ResonanzGuitarAudioProcessor::ResonanzGuitarAudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "RESONANZ_PARAMS", createParameterLayout())
{
    pickPosParam        = apvts.getRawParameterValue ("pickPos");
    pickupPosParam      = apvts.getRawParameterValue ("pickupPos");
    brightnessParam     = apvts.getRawParameterValue ("brightness");
    dampingParam        = apvts.getRawParameterValue ("damping");
    sustainParam        = apvts.getRawParameterValue ("sustain");
    stiffnessParam      = apvts.getRawParameterValue ("stiffness");
    palmMuteParam       = apvts.getRawParameterValue ("palmMute");
    driveParam          = apvts.getRawParameterValue ("drive");
    toneParam           = apvts.getRawParameterValue ("tone");

    playModeParam       = apvts.getRawParameterValue ("playMode");
    strumDirParam       = apvts.getRawParameterValue ("strumDir");
    strumSpeedParam     = apvts.getRawParameterValue ("strumSpeed");
    strumHumanizeParam  = apvts.getRawParameterValue ("strumHumanize");
    arpPatternParam     = apvts.getRawParameterValue ("arpPattern");
    arpRateParam        = apvts.getRawParameterValue ("arpRate");
    arpOctavesParam     = apvts.getRawParameterValue ("arpOctaves");
    arpGateParam        = apvts.getRawParameterValue ("arpGate");

    outputGainParam     = apvts.getRawParameterValue ("outputGain");
    limiterCeilingParam = apvts.getRawParameterValue ("limiterCeiling");
    limiterModeParam    = apvts.getRawParameterValue ("limiterMode");
}

void ResonanzGuitarAudioProcessor::queueUiNote (int stringIndex, int midiNote, float velocity) noexcept
{
    if (midiNote < 0 || midiNote > 127 || ! std::isfinite (velocity))
        return;

    int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
    uiNoteFifo.prepareToWrite (1, start1, size1, start2, size2);
    if (size1 > 0)
        uiNoteEvents[static_cast<std::size_t> (start1)] = { stringIndex, midiNote, velocity };
    else if (size2 > 0)
        uiNoteEvents[static_cast<std::size_t> (start2)] = { stringIndex, midiNote, velocity };
    uiNoteFifo.finishedWrite (size1 + size2);
}

juce::AudioProcessorValueTreeState::ParameterLayout ResonanzGuitarAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // Physical Modeling Guitar
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "pickPos", 1 }, "Pick Position",
        juce::NormalisableRange<float> (0.08f, 0.48f, 0.005f), 0.22f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "pickupPos", 1 }, "Pickup Position",
        juce::NormalisableRange<float> (0.08f, 0.28f, 0.005f), 0.14f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "brightness", 1 }, "Brightness",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.65f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "damping", 1 }, "Damping",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.32f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "sustain", 1 }, "Sustain",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.72f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "stiffness", 1 }, "String Stiffness",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.20f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "palmMute", 1 }, "Palm Mute",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "drive", 1 }, "Amp Drive",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.24f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "tone", 1 }, "Tone",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.68f));

    // Strumming & Arpeggio
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "playMode", 1 }, "Play Mode",
        juce::StringArray { "Poly", "Strum", "Arpeggio" }, 0));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "strumDir", 1 }, "Strum Direction",
        juce::StringArray { "Down", "Up", "Alternate" }, 2));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "strumSpeed", 1 }, "Strum Speed (ms)",
        juce::NormalisableRange<float> (5.0f, 90.0f, 0.5f), 26.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "strumHumanize", 1 }, "Humanize",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.25f));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "arpPattern", 1 }, "Arp Pattern",
        juce::StringArray { "Up", "Down", "Up-Down", "Random" }, 0));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "arpRate", 1 }, "Arp Rate",
        juce::StringArray { "1/4", "1/8", "1/8T", "1/16", "1/32" }, 3));

    params.push_back (std::make_unique<juce::AudioParameterInt> (
        juce::ParameterID { "arpOctaves", 1 }, "Arp Octaves", 1, 3, 1));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "arpGate", 1 }, "Arp Gate",
        juce::NormalisableRange<float> (0.15f, 0.98f, 0.01f), 0.72f));

    // Safety Output Stage
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "outputGain", 1 }, "Output Gain (dB)",
        juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "limiterCeiling", 1 }, "Safety Ceiling (dBFS)",
        juce::NormalisableRange<float> (-6.0f, -0.1f, 0.1f), -0.3f));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "limiterMode", 1 }, "Safety Limiter Mode",
        juce::StringArray { "Limiter + Soft Clip", "Soft Clip Only", "Brickwall Limiter" }, 0));

    return { params.begin(), params.end() };
}

void ResonanzGuitarAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock);
}

void ResonanzGuitarAudioProcessor::releaseResources()
{
    engine.reset();
    uiNoteFifo.reset();
}

bool ResonanzGuitarAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

resonanz::dsp::SynthParams ResonanzGuitarAudioProcessor::readParameters() const noexcept
{
    resonanz::dsp::SynthParams p;
    p.stringParams.pickPosition   = pickPosParam->load (std::memory_order_relaxed);
    p.stringParams.pickupPosition = pickupPosParam->load (std::memory_order_relaxed);
    p.stringParams.brightness     = brightnessParam->load (std::memory_order_relaxed);
    p.stringParams.damping        = dampingParam->load (std::memory_order_relaxed);
    p.stringParams.sustain        = sustainParam->load (std::memory_order_relaxed);
    p.stringParams.stiffness      = stiffnessParam->load (std::memory_order_relaxed);
    p.stringParams.palmMute       = palmMuteParam->load (std::memory_order_relaxed);

    p.drive = driveParam->load (std::memory_order_relaxed);
    p.tone  = toneParam->load (std::memory_order_relaxed);

    p.performance.playMode       = static_cast<resonanz::dsp::PlayMode> (static_cast<int> (std::round (playModeParam->load (std::memory_order_relaxed))));
    p.performance.strumDirection = static_cast<resonanz::dsp::StrumDirection> (static_cast<int> (std::round (strumDirParam->load (std::memory_order_relaxed))));
    p.performance.strumSpeedMs   = strumSpeedParam->load (std::memory_order_relaxed);
    p.performance.strumHumanize  = strumHumanizeParam->load (std::memory_order_relaxed);
    p.performance.arpPattern     = static_cast<resonanz::dsp::ArpPattern> (static_cast<int> (std::round (arpPatternParam->load (std::memory_order_relaxed))));
    p.performance.arpRate        = static_cast<resonanz::dsp::ArpRate> (static_cast<int> (std::round (arpRateParam->load (std::memory_order_relaxed))));
    p.performance.arpOctaves     = static_cast<int> (std::round (arpOctavesParam->load (std::memory_order_relaxed)));
    p.performance.arpGate        = arpGateParam->load (std::memory_order_relaxed);

    p.outputGainDb     = outputGainParam->load (std::memory_order_relaxed);
    p.limiterCeilingDb = limiterCeilingParam->load (std::memory_order_relaxed);
    p.limiterMode      = static_cast<resonanz::dsp::LimiterMode> (static_cast<int> (std::round (limiterModeParam->load (std::memory_order_relaxed))));
    return p;
}

void ResonanzGuitarAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    // Protecao de hardware da CPU contra denormals (FTZ/DAZ) durante todo o processBlock
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    buffer.clear();

    if (numSamples <= 0 || numChannels <= 0)
        return;

    const auto params = readParameters();

    // Consome as notas das cordas e do teclado desenhados na interface.
    int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
    uiNoteFifo.prepareToRead (uiNoteFifo.getNumReady(), start1, size1, start2, size2);
    const auto dispatchUiNotes = [&] (int start, int size)
    {
        for (int index = 0; index < size; ++index)
        {
            const auto& event = uiNoteEvents[static_cast<std::size_t> (start + index)];
            engine.pushStringNoteOn (0, event.stringIndex, event.midiNote, event.velocity, params);
        }
    };
    dispatchUiNotes (start1, size1);
    dispatchUiNotes (start2, size2);
    uiNoteFifo.finishedRead (size1 + size2);

    // Obtem BPM do host DAW (padrao 120 BPM caso nao disponivel)
    double bpm = 120.0;
    if (auto* audioPlayHead = getPlayHead())
    {
        if (auto pos = audioPlayHead->getPosition())
        {
            if (auto hostBpm = pos->getBpm())
            {
                if (std::isfinite (*hostBpm) && *hostBpm >= 25.0 && *hostBpm <= 300.0)
                    bpm = *hostBpm;
            }
        }
    }

    // Processa eventos MIDI recebidos da DAW
    for (const auto metadata : midiMessages)
    {
        const auto msg = metadata.getMessage();
        const int sampleOffset = std::clamp (metadata.samplePosition, 0, numSamples - 1);

        if (msg.isNoteOn (false))
        {
            engine.pushNoteOn (sampleOffset, msg.getNoteNumber(), msg.getFloatVelocity(), params);
        }
        else if (msg.isNoteOff (true))
        {
            engine.pushNoteOff (sampleOffset, msg.getNoteNumber(), params);
        }
        else if (msg.isPitchWheel())
        {
            const float normWheel = (static_cast<float> (msg.getPitchWheelValue()) - 8192.0f) / 8192.0f;
            engine.setPitchBendSemitones (normWheel * 2.0f);
        }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
        {
            engine.allNotesOff();
        }
    }

    float* left = buffer.getWritePointer (0);
    float* right = (numChannels > 1) ? buffer.getWritePointer (1) : nullptr;

    // Renderizacao do motor fisico + estagio de seguranca (SafetyOutputStage: NaN/Inf/denormals + Limiter/Clipper)
    engine.renderBlock (left, right, numSamples, bpm, params);

    // Garantia adicional para quaisquer canais extras alem de estereo
    for (int ch = 2; ch < numChannels; ++ch)
        buffer.clear (ch, 0, numSamples);
}

juce::AudioProcessorEditor* ResonanzGuitarAudioProcessor::createEditor()
{
    return new ResonanzGuitarAudioProcessorEditor (*this);
}

void ResonanzGuitarAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void ResonanzGuitarAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ResonanzGuitarAudioProcessor();
}
