#include <juce_audio_basics/juce_audio_basics.h>
#include "KeyboardMapping.h"
#include "StringEngine.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <stdexcept>

namespace {
void require(bool ok,const char* message) {
    if(!ok) throw std::runtime_error(message);
}
void testPcMapping() {
    require(resonanz::keyboardKeys=="awsedftgyhujkolp;'","PC keys must follow the chromatic piano mapping");
    require(resonanz::keyboardBaseOctave*12==60,"A must play MIDI 60 (C4)");
    require(resonanz::keyboardBaseOctave*12+static_cast<int>(resonanz::keyboardKeys.size())-1==77,"Apostrophe must play MIDI 77 (F5)");
    require(resonanz::keyboardMidiChannel==1,"PC/mouse MIDI output channel must be 1");
    require(resonanz::keyboardLowestNote==12 && resonanz::keyboardHighestNote==108,"Mouse range must match the synthesis engine");
}
void testExternalController() {
    juce::MidiKeyboardState state;
    juce::MidiBuffer midi;
    midi.addEvent(juce::MidiMessage::noteOn(3,69,0.7f),19);
    midi.addEvent(juce::MidiMessage::pitchWheel(3,10000),40);
    midi.addEvent(juce::MidiMessage::controllerEvent(3,64,127),90);
    state.processNextMidiBuffer(midi,0,512,true);
    require(state.isNoteOn(3,69),"External MIDI must light the matching note on its original channel");
    require(midi.getNumEvents()==3,"External MIDI must not be duplicated");
    auto it=midi.begin();
    require((*it).samplePosition==19 && (*it).getMessage().getChannel()==3,"External note timing/channel must stay unchanged");
    midi.clear(); midi.addEvent(juce::MidiMessage::noteOff(3,69),23);
    state.processNextMidiBuffer(midi,0,512,true);
    require(!state.isNoteOn(3,69),"External release must clear the visible key");
}
void testMouseAndPcInjection() {
    juce::MidiKeyboardState state;
    juce::MidiBuffer midi;
    state.noteOn(1,60,0.8f); state.noteOn(1,64,0.8f); state.noteOn(1,67,0.8f);
    midi.addEvent(juce::MidiMessage::noteOn(2,48,0.6f),256);
    state.processNextMidiBuffer(midi,0,512,true);
    require(midi.getNumEvents()==4,"Three UI notes and one controller note must be merged");
    require(state.isNoteOn(1,60) && state.isNoteOn(1,64) && state.isNoteOn(1,67) && state.isNoteOn(2,48),"Chords and controller notes must coexist");
    for(const auto event:midi)
        require(event.samplePosition>=0 && event.samplePosition<512,"Injected events must lie inside the audio block");
    midi.clear(); state.noteOff(1,60,0.0f); state.noteOff(1,64,0.0f); state.noteOff(1,67,0.0f);
    state.processNextMidiBuffer(midi,0,512,true);
    require(midi.getNumEvents()==3,"UI key release must inject three note-offs");
    for(const auto event:midi) require(event.getMessage().isNoteOff(),"Released UI keys must send note-off, not note-on");
    require(state.isNoteOn(2,48),"Releasing UI keys must not stop a different-channel controller note");
    midi.clear(); state.processNextMidiBuffer(midi,0,512,true);
    require(midi.isEmpty(),"UI events must be consumed exactly once");
}
void testChannelAllNotesOff() {
    juce::MidiKeyboardState state;
    juce::MidiBuffer midi;
    state.processNextMidiEvent(juce::MidiMessage::noteOn(1,60,0.8f));
    state.processNextMidiEvent(juce::MidiMessage::noteOn(2,67,0.8f));
    midi.addEvent(juce::MidiMessage::allNotesOff(1),0);
    state.processNextMidiBuffer(midi,0,512,true);
    require(!state.isNoteOn(1,60) && state.isNoteOn(2,67),"CC123 must clear only its own MIDI channel");
}
void testReset() {
    juce::MidiKeyboardState state; juce::MidiBuffer midi;
    state.noteOn(1,60,0.8f); state.reset();
    state.processNextMidiBuffer(midi,0,512,true);
    require(!state.isNoteOn(1,60) && midi.isEmpty(),"Playback restart must clear stale keyboard notes and pending events");
}
void testKeyboardDrivesAudio() {
    juce::MidiKeyboardState state; juce::MidiBuffer midi;
    resonanz::StringEngine engine; engine.prepare(44100);
    state.noteOn(1,60,resonanz::keyboardVelocity);
    state.processNextMidiBuffer(midi,0,512,true);
    for(const auto event:midi) {
        const auto m=event.getMessage();
        if(m.isNoteOn()) engine.noteOn(m.getChannel(),m.getNoteNumber(),m.getFloatVelocity());
    }
    double energy=0;
    for(int i=0;i<44100;++i) for(float s:engine.tick()) energy+=s*s;
    require(std::isfinite(energy) && energy>0.01,"UI note must generate audio through the existing string engine");
    midi.clear(); state.noteOff(1,60,0.0f); state.processNextMidiBuffer(midi,0,512,true);
    for(const auto event:midi) {
        const auto m=event.getMessage();
        if(m.isNoteOff()) engine.noteOff(m.getChannel(),m.getNoteNumber());
    }
    for(int i=0;i<88200;++i) engine.tick();
    energy=0;
    for(int i=0;i<4410;++i) for(float s:engine.tick()) energy+=s*s;
    require(energy<1e-8,"Releasing the UI note must decay to silence");
}
}
int main() {
    try {
        testPcMapping(); testExternalController(); testMouseAndPcInjection();
        testChannelAllNotesOff(); testReset(); testKeyboardDrivesAudio();
        std::cout<<"PASS: PC mapping, external MIDI, UI injection/release, chords, channels, reset, synthesized audio\n";
    } catch(const std::exception& e) { std::cerr<<"FAIL: "<<e.what()<<'\n'; return EXIT_FAILURE; }
}
