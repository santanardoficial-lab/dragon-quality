#pragma once
#include "Voice.h"
#include "Effects.h"
#include <atomic>

class SynthEngine
{
public:
    static constexpr int maxVoices = 64;

    void prepare (double sampleRate);
    void process (juce::AudioBuffer<float>&, const juce::MidiBuffer&, const EngineParams&);
    int activeVoices() const { return active.load(); }

private:
    void handle (const juce::MidiMessage&, const EngineParams&);
    void noteOn (int note, float velocity, const EngineParams&);
    void noteOff (int note, const EngineParams&);
    void renderSegment (float* l, float* r, int n, const EngineParams&);
    Voice& allocate (int limit);

    std::array<Voice, maxVoices> voices;
    juce::Array<int> held;              // notas pulsadas (para legato y portamento)
    Reverb reverb;
    EngineParams smoothed;
    bool first = true, pedal = false;
    float bend = 0, wheel = 0, outGain = 0, expression = 1;
    int lastNote = -1;
    juce::uint64 counter = 0;
    double sr = 44100;
    std::atomic<int> active { 0 };
};
