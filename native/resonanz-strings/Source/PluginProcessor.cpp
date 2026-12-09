#include "JuceHeader.h" // Generated JUCE module and plugin metadata definitions.
#include "PluginProcessor.h"
#include "PluginEditor.h"

juce::AudioProcessorValueTreeState::ParameterLayout ResonanzStringsProcessor::makeParameters() {
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    auto add = [&layout](const char* id, const char* name, float low, float high, float initial) {
        layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { id, 1 }, name,
                   juce::NormalisableRange<float> { low, high, 0.001f }, initial));
    };
    add("pressure", "Bow pressure", 0.0f, 1.0f, 0.55f);
    add("speed", "Bow speed", 0.0f, 1.0f, 0.45f);
    add("position", "Bow position", 0.06f, 0.30f, 0.16f);
    add("body", "Body resonance", 0.0f, 1.0f, 0.70f);
    add("damping", "String damping", 0.0f, 1.0f, 0.35f);
    add("vibrato", "Vibrato", 0.0f, 1.0f, 0.18f);
    add("output", "Output (dB)", -36.0f, 12.0f, -6.0f);
    juce::StringArray names;
    for (const auto& instrument : resonanz::instruments) names.add(instrument.name);
    layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID { "instrument", 1 }, "Instrument", names, 0));
    return layout;
}
ResonanzStringsProcessor::ResonanzStringsProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "ResonanzStringsState", makeParameters()) {
    constexpr std::array<const char*, 7> ids { "pressure", "speed", "position", "body", "damping", "vibrato", "output" };
    for (std::size_t i = 0; i < ids.size(); ++i) values[i] = parameters.getRawParameterValue(ids[i]);
    instrumentValue = parameters.getRawParameterValue("instrument");
    installDawPresetsIfMissing();
}
int ResonanzStringsProcessor::getCurrentProgram() {
    return juce::jlimit(0, resonanz::instrumentCount - 1, static_cast<int>(std::lround(instrumentValue->load())));
}
const juce::String ResonanzStringsProcessor::getProgramName(int index) {
    if (index < 0 || index >= resonanz::instrumentCount) return {};
    const auto& instrument = resonanz::instruments[static_cast<std::size_t>(index)];
    return juce::String(instrument.family) == "CELLO" ? "Cello - " + juce::String(instrument.name) : "Violin - " + juce::String(instrument.name);
}
// Loading a preset selects the instrument body and recalls its knob positions.
void ResonanzStringsProcessor::setCurrentProgram(int index) {
    if (index < 0 || index >= resonanz::instrumentCount) return;
    const auto& preset = resonanz::instruments[static_cast<std::size_t>(index)];
    auto set = [this](const char* id, double value) {
        if (auto* parameter = parameters.getParameter(id))
            parameter->setValueNotifyingHost(parameter->convertTo0to1(static_cast<float>(value)));
    };
    set("instrument", index);
    set("pressure", preset.pressure); set("speed", preset.speed); set("position", preset.position);
    set("body", preset.body); set("damping", preset.damping); set("vibrato", preset.vibrato);
    set("output", preset.outputDb);
}
bool ResonanzStringsProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
    return layouts.getMainInputChannelSet().isDisabled()
        && (layouts.getMainOutputChannelSet() == juce::AudioChannelSet::mono()
            || layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo());
}
void ResonanzStringsProcessor::prepareToPlay(double sampleRate, int) {
    model.setInstrument(getCurrentProgram());
    model.prepare(sampleRate);
    safety.prepare(sampleRate);
    gain.reset(sampleRate, 0.020);
    gain.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(values[6]->load()));
    keyboard.reset(); outputPeak.store(0.0f);
    setLatencySamples(0);
}
void ResonanzStringsProcessor::releaseResources() { model.allNotesOff(true); safety.reset(); }
void ResonanzStringsProcessor::handleMidi(const juce::MidiMessage& message) noexcept {
    if (message.isNoteOn()) model.noteOn(message.getNoteNumber(), message.getFloatVelocity());
    else if (message.isNoteOff()) model.noteOff(message.getNoteNumber());
    else if (message.isPitchWheel()) model.pitchWheel(message.getPitchWheelValue());
    else if (message.isController()) model.controller(message.getControllerNumber(), message.getControllerValue());
    else if (message.isAllSoundOff()) model.allNotesOff(true);
    else if (message.isAllNotesOff()) model.allNotesOff();
}
void ResonanzStringsProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) {
    // Hardware FTZ/DAZ where supported; the final pass also explicitly removes subnormals.
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    const int samples = buffer.getNumSamples();
    const int channels = buffer.getNumChannels();
    keyboard.processNextMidiBuffer(midi, 0, samples, true);
    resonanz::Parameters p;
    p.pressure = values[0]->load(); p.speed = values[1]->load(); p.position = values[2]->load();
    p.body = values[3]->load(); p.damping = values[4]->load(); p.vibrato = values[5]->load();
    model.setInstrument(getCurrentProgram());
    model.setParameters(p);
    const float outputDb = values[6]->load();
    gain.setTargetValue(juce::Decibels::decibelsToGain(std::isfinite(outputDb) ? juce::jlimit(-36.0f, 12.0f, outputDb) : -36.0f));
    auto event = midi.cbegin();
    const auto end = midi.cend();
    for (int sample = 0; sample < samples; ++sample) {
        while (event != end && (*event).samplePosition <= sample) {
            handleMidi((*event).getMessage()); ++event;
        }
        const float out = static_cast<float>(model.tick()) * gain.getNextValue();
        if (channels > 0) buffer.setSample(0, sample, out);
        if (channels > 1) buffer.setSample(1, sample, out);
    }
    // Events at/after an empty block still update voice state; nothing is silently dropped.
    while (event != end) { handleMidi((*event).getMessage()); ++event; }
    midi.clear();
    float blockPeak = 0.0f;
    // Mandatory final audio operation: linked limiter -> hard clip -> finite/denormal scrub.
    // No gain, mixing, filtering or synthesis may be added after this pass.
    for (int sample = 0; sample < samples; ++sample) {
        float left = channels > 0 ? buffer.getSample(0, sample) : 0.0f;
        float right = channels > 1 ? buffer.getSample(1, sample) : left;
        safety.process(left, right);
        if (channels > 0) buffer.setSample(0, sample, left);
        if (channels > 1) buffer.setSample(1, sample, right);
        for (int channel = 2; channel < channels; ++channel) buffer.setSample(channel, sample, 0.0f);
        blockPeak = std::max(blockPeak, std::max(std::abs(left), std::abs(right)));
    }
    outputPeak.store(blockPeak, std::memory_order_relaxed);
}
juce::AudioProcessorEditor* ResonanzStringsProcessor::createEditor() { return new ResonanzStringsEditor(*this); }
void ResonanzStringsProcessor::getStateInformation(juce::MemoryBlock& data) {
    if (auto xml = parameters.copyState().createXml()) copyXmlToBinary(*xml, data);
}
void ResonanzStringsProcessor::setStateInformation(const void* data, int size) {
    if (auto xml = getXmlFromBinary(data, size))
        if (xml->hasTagName(parameters.state.getType())) parameters.replaceState(juce::ValueTree::fromXml(*xml));
}
juce::File ResonanzStringsProcessor::dawPresetFolder() {
    // Per-user VST3 preset location that hosts scan: Documents/VST3 Presets/<Vendor>/<Plugin>.
    return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
        .getChildFile("VST3 Presets").getChildFile(JucePlugin_Manufacturer).getChildFile(JucePlugin_Name);
}
// Builds a preset's state from the live state tree without touching the host-visible parameters.
juce::MemoryBlock ResonanzStringsProcessor::presetState(int index) {
    const auto& preset = resonanz::instruments[static_cast<std::size_t>(index)];
    auto state = parameters.copyState();
    auto put = [&state](const char* id, double value) {
        auto child = state.getChildWithProperty("id", id);
        if (! child.isValid()) { child = juce::ValueTree("PARAM"); child.setProperty("id", id, nullptr); state.appendChild(child, nullptr); }
        child.setProperty("value", value, nullptr);
    };
    put("instrument", index);
    put("pressure", preset.pressure); put("speed", preset.speed); put("position", preset.position);
    put("body", preset.body); put("damping", preset.damping); put("vibrato", preset.vibrato);
    put("output", preset.outputDb);
    juce::MemoryBlock data;
    if (auto xml = state.createXml()) copyXmlToBinary(*xml, data);
    return data;
}
int ResonanzStringsProcessor::exportDawPresets(juce::File& folder) {
    folder = dawPresetFolder();
    if (! folder.createDirectory()) return 0;
    // JUCE VST3 component class ID: ABCDEF01 9182FAEB <manufacturer code> <plugin code>.
    const auto classId = (juce::String("ABCDEF019182FAEB") + juce::String::toHexString((juce::uint32) JucePlugin_ManufacturerCode).paddedLeft('0', 8)
                          + juce::String::toHexString((juce::uint32) JucePlugin_PluginCode).paddedLeft('0', 8)).toUpperCase();
    int written = 0;
    for (int i = 0; i < resonanz::instrumentCount; ++i) {
        const auto state = presetState(i);
        juce::MemoryOutputStream out;
        out.write("VST3", 4); out.writeInt(1); out.write(classId.toRawUTF8(), 32);
        const juce::int64 dataOffset = 48, listOffset = dataOffset + (juce::int64) state.getSize();
        out.writeInt64(listOffset);
        out.write(state.getData(), state.getSize());
        out.write("List", 4); out.writeInt(1);
        out.write("Comp", 4); out.writeInt64(dataOffset); out.writeInt64((juce::int64) state.getSize());
        folder.getChildFile(juce::File::createLegalFileName(getProgramName(i)) + ".vstpreset").deleteFile(); // old unnumbered name
        auto file = folder.getChildFile(juce::String(i + 1).paddedLeft('0', 2) + " - "
                                        + juce::File::createLegalFileName(getProgramName(i)) + ".vstpreset");
        if (file.replaceWithData(out.getData(), out.getDataSize())) ++written;
    }
    return written;
}
// Installs the 8 factory presets automatically the first time the plugin loads, so the
// DAW preset browser lists them without the user having to press any button.
void ResonanzStringsProcessor::installDawPresetsIfMissing() {
    static std::atomic<bool> done { false };
    if (done.exchange(true)) return;
    const auto folder = dawPresetFolder();
    if (folder.findChildFiles(juce::File::findFiles, false, "*.vstpreset").size() >= resonanz::instrumentCount) return;
    juce::File target; exportDawPresets(target);
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ResonanzStringsProcessor(); }
