#include "Effects.h"

namespace { constexpr float baseMs[8] = { 29.7f, 37.1f, 41.1f, 43.7f, 53.3f, 59.9f, 67.3f, 73.1f }; }

void Reverb::prepare (double sampleRate)
{
    sr = sampleRate;
    for (int i = 0; i < lines; ++i)
        buffer[(size_t) i].assign ((size_t) (baseMs[i] * 0.0017 * sr) + 8, 0.0f);
    pre.assign ((size_t) (0.25 * sr) + 8, 0.0f);
    reset();
}

void Reverb::reset()
{
    for (auto& b : buffer) std::fill (b.begin(), b.end(), 0.0f);
    std::fill (pre.begin(), pre.end(), 0.0f);
    lp.fill (0); pos.fill (0); prePos = 0; wet = 0; dry = 1;
}

void Reverb::process (float* left, float* right, int n, const EngineParams& p)
{
    const float targetWet = p.revOn ? p.revWet : 0.0f;
    const float targetDry = p.revOn ? p.revDry : 1.0f;
    const float smooth = 1.0f - std::exp (-1.0f / (0.02f * (float) sr));
    const int preDelay = juce::jlimit (1, (int) pre.size() - 1, (int) (p.revPre * 0.001 * sr));
    const float damp = p.revDamp * 0.75f;

    std::array<float, lines> fb {};
    std::array<int, lines> length {};
    for (size_t i = 0; i < lines; ++i)
    {
        // El tamaño se suaviza por bloque para evitar chasquidos
        size += (p.revSize - size) * 0.002f;
        length[i] = juce::jlimit (4, (int) buffer[i].size() - 1,
                                  (int) (baseMs[i] * 0.001 * sr * (0.5 + 1.1 * size)));
        fb[i] = std::pow (10.0f, -3.0f * (float) length[i] / (float) (p.revDecay * sr));
    }

    for (int s = 0; s < n; ++s)
    {
        wet += (targetWet - wet) * smooth;
        dry += (targetDry - dry) * smooth;

        pre[(size_t) prePos] = (left[s] + right[s]) * 0.5f;
        const int read = (prePos - preDelay + (int) pre.size()) % (int) pre.size();
        const float in = pre[(size_t) read];
        prePos = (prePos + 1) % (int) pre.size();

        std::array<float, lines> out {};
        float sum = 0;
        for (size_t i = 0; i < lines; ++i)
        {
            const int sz = (int) buffer[i].size();
            const float v = buffer[i][(size_t) ((pos[i] - length[i] + sz) % sz)];
            lp[i] = v + (lp[i] - v) * damp;
            out[i] = lp[i];
            sum += out[i];
        }
        sum *= 2.0f / lines;
        for (size_t i = 0; i < lines; ++i)
        {
            buffer[i][(size_t) pos[i]] = (out[i] - sum) * fb[i] + in * 0.35f + 1.0e-18f;
            pos[i] = (pos[i] + 1) % (int) buffer[i].size();
        }

        left[s]  = left[s]  * dry + (out[0] - out[1] + out[2] - out[3] + out[4] - out[5]) * 0.5f * wet;
        right[s] = right[s] * dry + (out[2] + out[3] - out[4] - out[5] + out[6] - out[7]) * 0.5f * wet;
    }
}
