#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

juce::AudioProcessorValueTreeState::ParameterLayout ResonanzProcessor::makeParameters() {
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"instrument",1},"Instrumento",juce::StringArray{"Violino","Cello"},0));
    layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"pressure",1},"Pressão do arco",juce::NormalisableRange<float>{0.05f,0.95f},0.55f));
    layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"position",1},"Posição do arco",juce::NormalisableRange<float>{0.05f,0.45f},0.15f));
    layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"vibrato",1},"Vibrato",juce::NormalisableRange<float>{0.0f,1.0f},0.15f));
    layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"attack",1},"Ataque (s)",juce::NormalisableRange<float>{0.005f,2.0f,0.001f,0.4f},0.04f));
    layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"release",1},"Release (s)",juce::NormalisableRange<float>{0.02f,3.0f,0.001f,0.4f},0.35f));
    layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"gain",1},"Saída (dB)",juce::NormalisableRange<float>{-36.0f,12.0f,0.1f},-6.0f));
    return layout;
}
ResonanzProcessor::ResonanzProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output",juce::AudioChannelSet::stereo(),true)),
      parameters(*this,nullptr,"ResonanzState",makeParameters()) {
    const char* ids[7]={"instrument","pressure","position","vibrato","attack","release","gain"};
    for(std::size_t i=0;i<values.size();++i) values[i]=parameters.getRawParameterValue(ids[i]);
}
bool ResonanzProcessor::isBusesLayoutSupported(const BusesLayout& layout) const {
    return layout.getMainInputChannelSet().isDisabled() &&
        (layout.getMainOutputChannelSet()==juce::AudioChannelSet::mono() || layout.getMainOutputChannelSet()==juce::AudioChannelSet::stereo());
}
void ResonanzProcessor::prepareToPlay(double rate, int) {
    keyboardState.reset();
    engine.prepare(rate); safety.prepare(rate);
    outputGain.reset(rate,0.02);
    outputGain.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(values[6]->load()));
}
void ResonanzProcessor::releaseResources() { engine.reset(); safety.reset(); keyboardState.reset(); }
void ResonanzProcessor::handleMidi(const juce::MidiMessage& message) {
    const int channel=message.getChannel();
    if(message.isNoteOn()) engine.noteOn(channel,message.getNoteNumber(),message.getFloatVelocity());
    else if(message.isNoteOff()) engine.noteOff(channel,message.getNoteNumber());
    else if(message.isPitchWheel()) engine.pitchWheel(channel,message.getPitchWheelValue());
    else if(message.isAllSoundOff()) engine.allNotesOff(channel,true);
    else if(message.isAllNotesOff()) engine.allNotesOff(channel,false);
    else if(message.isController() && message.getControllerNumber()==64) engine.sustain(channel,message.getControllerValue()>=64);
    else if(message.isController() && message.getControllerNumber()==121) { engine.sustain(channel,false); engine.pitchWheel(channel,8192); }
}
void ResonanzProcessor::render(juce::AudioBuffer<float>& buffer,int first,int count) {
    for(int i=first;i<first+count;++i) {
        const auto frame=engine.tick(); const float gain=outputGain.getNextValue();
        if(buffer.getNumChannels()==1) buffer.setSample(0,i,0.5f*(frame[0]+frame[1])*gain);
        else { buffer.setSample(0,i,frame[0]*gain); buffer.setSample(1,i,frame[1]*gain); }
    }
}
void ResonanzProcessor::processBlock(juce::AudioBuffer<float>& buffer,juce::MidiBuffer& midi) {
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    const int channels=buffer.getNumChannels(), samples=buffer.getNumSamples();
    if(channels<1 || channels>2) { midi.clear(); return; }
    resonanz::Controls control;
    control.instrument=static_cast<int>(values[0]->load());
    control.pressure=values[1]->load(); control.position=values[2]->load();
    control.vibrato=values[3]->load(); control.attack=values[4]->load(); control.release=values[5]->load();
    engine.setControls(control);
    outputGain.setTargetValue(juce::Decibels::decibelsToGain(values[6]->load()));
    // Merge mouse/PC notes with the host MIDI stream; also update the visible keys.
    // A zero-sample block has no valid event positions. Keep UI events for the next block.
    if(samples>0) keyboardState.processNextMidiBuffer(midi,0,samples,true);
    // JUCE tracks CC123, but CC120 also needs to clear the keyboard display.
    for(const auto metadata:midi)
        if(metadata.getMessage().isAllSoundOff())
            keyboardState.processNextMidiEvent(juce::MidiMessage::allNotesOff(metadata.getMessage().getChannel()));
    int cursor=0;
    for(const auto metadata:midi) {
        const int position=juce::jlimit(cursor,samples,metadata.samplePosition);
        render(buffer,cursor,position-cursor);
        handleMidi(metadata.getMessage()); cursor=position;
    }
    render(buffer,cursor,samples-cursor); midi.clear();
    // LAST output operation: sanitize NaN/Inf/tiny values, linked peak limiter,
    // soft clipper, hard ceiling, then sanitize again. Never bypassable.
    for(int i=0;i<samples;++i) {
        float frame[2]={buffer.getSample(0,i),channels==2 ? buffer.getSample(1,i):0};
        safety.process(frame,channels);
        for(int c=0;c<channels;++c) buffer.setSample(c,i,frame[c]);
    }
}
juce::AudioProcessorEditor* ResonanzProcessor::createEditor() { return new ResonanzEditor(*this); }
void ResonanzProcessor::getStateInformation(juce::MemoryBlock& data) {
    if(auto xml=parameters.copyState().createXml()) copyXmlToBinary(*xml,data);
}
void ResonanzProcessor::setStateInformation(const void* data,int size) {
    if(auto xml=getXmlFromBinary(data,size)) if(xml->hasTagName(parameters.state.getType())) parameters.replaceState(juce::ValueTree::fromXml(*xml));
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ResonanzProcessor(); }
