#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <vector>
#include "Voice.h"

// Reverberación FDN de 8 líneas con matriz Householder
class Reverb
{
public:
    void prepare (double sampleRate);
    void reset();
    void process (float* left, float* right, int numSamples, const EngineParams&);

private:
    static constexpr int lines = 8;
    double sr = 44100;
    std::array<std::vector<float>, lines> buffer;
    std::array<int, lines> pos {};
    std::array<float, lines> lp {};
    std::vector<float> pre;
    int prePos = 0;
    float size = 0.6f, wet = 0, dry = 1;
};

// Protección contra clipping: lineal hasta 0.8, rodilla suave hasta 1.0
inline float softLimit (float x)
{
    const float a = std::abs (x);
    if (a <= 0.8f) return x;
    return std::copysign (0.8f + 0.199f * std::tanh ((a - 0.8f) / 0.2f), x);
}
