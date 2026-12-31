#include "Voice.h"

namespace
{
    constexpr double twoPi = juce::MathConstants<double>::twoPi;
    double polyBlep (double t, double dt)
    {
        if (t < dt)       { t /= dt;             return t + t - t * t - 1.0; }
        if (t > 1.0 - dt) { t = (t - 1.0) / dt;  return t * t + t + t + 1.0; }
        return 0.0;
    }
    double wrap (double x) { return x - std::floor (x); }
}

void Voice::prepare (double sampleRate) { sr = sampleRate; kill(); f1L.reset(); f2L.reset(); f1R.reset(); f2R.reset(); }

void Voice::start (int note, float vel, float glideFrom, const EngineParams& p, juce::uint64 order)
{
    const bool wasIdle = stage == idle;
    midiNote = note; velocity = vel; target = (float) note; current = glideFrom;
    age = order; time = 0; filterEnv = 1; holdSamples = -1;
    keyDown = true; pedalHeld = false; stage = attack;

    if (wasIdle) // una voz robada conserva fases y filtros para no producir clics
    {
        env = 0; lastGain = 0; subPhase = 0; subLp1 = subLp2 = 0;
        f1L.reset(); f2L.reset(); f1R.reset(); f2R.reset();
        for (int i = 0; i < maxUnison; ++i)
        {
            const double offset = i == 0 ? 0.0 : rng.nextDouble();
            ph1[(size_t) i] = wrap (p.phase / 360.0 + offset);
            ph2[(size_t) i] = offset;
        }
    }
}

void Voice::noteOff (const EngineParams& p)
{
    keyDown = false; pedalHeld = false;
    if (stage == idle || stage == release) return;

    if (p.susOn)
    {
        releaseTime = p.susRel;
        holdSamples = (int) (p.susTime * sr);
    }
    else
    {
        releaseTime = p.r;
        stage = release;
    }
}

float Voice::oscillator (int wave, double t, double dt, float pw)
{
    switch (wave)
    {
        case 0:  return (float) std::sin (twoPi * t);
        case 1:  return (float) (2.0 * t - 1.0 - polyBlep (t, dt));
        case 2:
        case 4:
        {
            const double width = wave == 2 ? 0.5 : (double) pw;
            double v = t < width ? 1.0 : -1.0;
            v += polyBlep (t, dt) - polyBlep (wrap (t + 1.0 - width), dt);
            return (float) (v - (2.0 * width - 1.0));
        }
        case 3:  return (float) (1.0 - 4.0 * std::abs (t - 0.5));
        default: return rng.nextFloat() * 2.0f - 1.0f;
    }
}

// Se llama con bloques cortos (máx. 32 muestras): tasa de control
void Voice::render (float* left, float* right, int n, const EngineParams& p,
                    float pitchBend, float modWheel)
{
    if (stage == idle) return;
    const float blockTime = (float) (n / sr);

    // Portamento
    if (p.porOn && p.porTime > 0.001f)
        current += (target - current) * (1.0f - std::exp (-5.0f * blockTime / p.porTime));
    else
        current = target;

    // Vibrato (con retardo) + rueda de modulación
    float vibCents = 0;
    if (p.vibOn)
        vibCents = p.vibDepth * p.vibInt * juce::jlimit (0.0f, 1.0f, (time - p.vibDelay) / 0.2f);
    vibCents += modWheel * 50.0f;
    const float vib = vibCents * 0.01f * (float) std::sin (twoPi * p.vibRate * time);
    time += blockTime;

    const float pitch = current + p.tune + pitchBend + vib + 12.0f * (float) p.octave;
    const double base = 440.0 * std::pow (2.0, (pitch - 69.0) / 12.0);
    const double dt1 = base * p.h1 / sr;
    const double dt2 = base * p.h2 * std::pow (2.0, (p.desb + p.fine / 100.0) / 12.0) / sr;

    const int uni = juce::jlimit (1, maxUnison, p.uni);
    std::array<double, maxUnison> ratio {};
    std::array<float, maxUnison> panL {}, panR {};
    for (int u = 0; u < uni; ++u)
    {
        const float pos = uni == 1 ? 0.0f : 2.0f * u / (uni - 1) - 1.0f;
        ratio[(size_t) u] = std::pow (2.0, pos * p.det / 1200.0);
        const float pan = (pos * p.spread * ((u & 1) ? -1.0f : 1.0f) + 1.0f) * 0.25f * juce::MathConstants<float>::pi;
        panL[(size_t) u] = std::cos (pan);
        panR[(size_t) u] = std::sin (pan);
    }
    const float uniGain = 1.0f / std::sqrt ((float) uni);

    // Filtro: coeficientes por bloque
    const float cut = juce::jlimit (20.0f, (float) (sr * 0.45),
                                    p.cutoff * std::pow (2.0f, p.fenv * 0.07f * filterEnv));
    filterEnv *= std::exp (-4.0f * blockTime / juce::jmax (0.01f, p.fdec));
    const float g = std::tan (juce::MathConstants<float>::pi * cut / (float) sr);
    const float k = 2.0f - 1.88f * p.res;
    const float a1 = 1.0f / (1.0f + g * (g + k)), a2 = g * a1, a3 = g * a2;
    const bool filtering = ! (p.ftype == 0 && p.cutoff > 19900.0f && p.res < 0.01f && p.fenv >= 0);
    const float driveGain = 1.0f + p.drive * 6.0f;
    const float driveComp = 1.0f / std::sqrt (driveGain);

    const float subGain = p.subOn ? juce::Decibels::decibelsToGain (p.sublv, -59.9f) : 0.0f;
    const double subDt = base / (p.suboct == 0 ? 2.0 : 4.0) / sr;
    const float subCoef = 1.0f - std::exp (-(float) twoPi * p.subfc / (float) sr);

    const float attackInc = 1.0f / (float) (juce::jmax (0.001f, p.a) * sr);
    const float decayCoef = std::exp (-4.6f / (float) (juce::jmax (0.005f, p.d) * sr));
    const float relCoef = std::exp (-6.9f / (float) (juce::jmax (0.008f, releaseTime) * sr));
    const float sustain = p.susOn ? juce::jmax (p.s, p.susAmt) : p.s;

    const float gain = (1.0f - p.velsens * (1.0f - velocity)) * 0.28f;
    const float gainStep = (gain - lastGain) / (float) n;
    const float fmDepth = p.fm * 2.0f / (float) juce::jmax (1, p.h1);

    for (int i = 0; i < n; ++i)
    {
        if (holdSamples >= 0 && holdSamples-- == 0) { stage = release; holdSamples = -1; }

        if (stage == attack)      { env += attackInc; if (env >= 1.0f) { env = 1.0f; stage = decay; } }
        else if (stage == decay)  env = sustain + (env - sustain) * decayCoef;
        else                      env *= relCoef;

        if (env < 0.0001f && (stage == release || (stage == decay && sustain < 0.0001f)))
        {
            kill();
            return;
        }

        float l = 0, r = 0;
        for (int u = 0; u < uni; ++u)
        {
            const auto idx = (size_t) u;
            const double inc1 = dt1 * ratio[idx], inc2 = dt2 * ratio[idx];
            const float o2 = oscillator (p.w2, ph2[idx], juce::jmin (0.49, inc2), p.pw);
            const double pm = fmDepth > 0 ? wrap (ph1[idx] + fmDepth * o2 / twoPi) : ph1[idx];
            const float o1 = oscillator (p.w1, pm, juce::jmin (0.49, inc1), p.pw);
            const float v = o1 * (1.0f - p.mix) + o2 * p.mix;
            l += v * panL[idx];
            r += v * panR[idx];
            ph1[idx] = wrap (ph1[idx] + inc1);
            ph2[idx] = wrap (ph2[idx] + inc2);
        }
        const float noise = p.noise > 0 ? (rng.nextFloat() * 2.0f - 1.0f) * p.noise * 0.7f : 0.0f;
        l = l * uniGain * 1.3f + noise;
        r = r * uniGain * 1.3f + noise;

        if (filtering)
        {
            float wl = l, wr = r;
            if (p.drive > 0) { wl = std::tanh (wl * driveGain) * driveComp; wr = std::tanh (wr * driveGain) * driveComp; }
            wl = f1L.process (wl, a1, a2, a3, k, p.ftype);
            wr = f1R.process (wr, a1, a2, a3, k, p.ftype);
            if (p.slope == 1)
            {
                wl = f2L.process (wl, a1, a2, a3, k, p.ftype);
                wr = f2R.process (wr, a1, a2, a3, k, p.ftype);
            }
            l += (wl - l) * p.famt;
            r += (wr - r) * p.famt;
        }

        if (p.subOn)
        {
            const float raw = oscillator (p.subw == 0 ? 0 : p.subw == 1 ? 3 : 2, subPhase, subDt, 0.5f);
            subPhase = wrap (subPhase + subDt);
            subLp1 += (raw - subLp1) * subCoef;
            subLp2 += (subLp1 - subLp2) * subCoef;
            l += subLp2 * subGain;
            r += subLp2 * subGain;
        }

        lastGain += gainStep;
        left[i]  += l * env * lastGain;
        right[i] += r * env * lastGain;
    }
}
