#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>

// Parámetros que lee el motor en cada bloque
struct EngineParams
{
    int w1 = 1, w2 = 1, h1 = 1, h2 = 1, uni = 1, subw = 0, suboct = 0;
    float mix = 0.5f, fm = 0, pw = 0.5f, phase = 0, noise = 0, fine = 0, det = 10, spread = 0.5f;
    float a = 0.01f, d = 0.3f, s = 0.8f, r = 0.3f, level = 0.8f;
    bool subOn = false; float sublv = -6, subfc = 300;
    float tune = 0, desb = 0, volume = 0, velsens = 0.6f;
    int voices = 16, octave = 0;
    int ftype = 0, slope = 1; float cutoff = 20000, res = 0, fenv = 0, drive = 0, famt = 1, fdec = 0.5f;
    bool vibOn = false; float vibRate = 5, vibDepth = 25, vibDelay = 0.3f, vibInt = 1;
    bool susOn = false; float susAmt = 0.5f, susTime = 0.2f, susRel = 1;
    bool revOn = false; float revSize = 0.6f, revDecay = 2, revPre = 20, revDamp = 0.5f, revWet = 0.3f, revDry = 1;
    bool porOn = false, porLeg = false; int porMode = 0; float porTime = 0.15f, porAmt = 1;
};

// Filtro de estado variable (topología TPT, estable con modulación)
struct SVF
{
    float ic1 = 0, ic2 = 0;
    void reset() { ic1 = ic2 = 0; }
    float process (float v0, float a1, float a2, float a3, float k, int type)
    {
        const float v3 = v0 - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2 * v1 - ic1;
        ic2 = 2 * v2 - ic2;
        return type == 0 ? v2 : type == 1 ? v0 - k * v1 - v2 : k * v1;
    }
};

class Voice
{
public:
    static constexpr int maxUnison = 7;
    enum Stage { idle, attack, decay, release };

    void prepare (double sampleRate);
    void start (int note, float velocity, float glideFrom, const EngineParams&, juce::uint64 order);
    void retarget (int note) { midiNote = note; target = (float) note; }
    void noteOff (const EngineParams&);
    void kill() { stage = idle; env = 0; }
    void render (float* left, float* right, int numSamples, const EngineParams&,
                 float pitchBend, float modWheel);

    bool isActive() const   { return stage != idle; }
    bool isReleasing() const { return stage == release || holdSamples >= 0; }
    float envelope() const  { return env; }

    int midiNote = -1;
    juce::uint64 age = 0;
    bool keyDown = false, pedalHeld = false;

private:
    float oscillator (int wave, double phase, double dt, float pw);

    double sr = 44100;
    std::array<double, maxUnison> ph1 {}, ph2 {};
    double subPhase = 0;
    Stage stage = idle;
    float env = 0, velocity = 1, current = 60, target = 60, time = 0, filterEnv = 1;
    float releaseTime = 0.3f, subLp1 = 0, subLp2 = 0, lastGain = 0;
    int holdSamples = -1;
    SVF f1L, f2L, f1R, f2R;
    juce::Random rng;
};
