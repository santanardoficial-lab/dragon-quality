#include "SynthEngine.h"

void SynthEngine::prepare (double sampleRate)
{
    sr = sampleRate;
    for (auto& v : voices) v.prepare (sr);
    reverb.prepare (sr);
    held.ensureStorageAllocated (128);
    held.clearQuick();
    first = true; pedal = false; bend = wheel = outGain = 0; expression = 1; lastNote = -1;
}

Voice& SynthEngine::allocate (int limit)
{
    int sounding = 0;
    for (auto& v : voices) if (v.isActive() && ! v.isReleasing()) ++sounding;

    if (sounding < limit)
        for (auto& v : voices)
            if (! v.isActive()) return v;

    // Robo de voz: primero la que se está apagando y suena más bajo; si no, la más antigua
    Voice* best = nullptr;
    for (auto& v : voices)
        if (v.isActive() && v.isReleasing() && (best == nullptr || v.envelope() < best->envelope()))
            best = &v;
    if (best == nullptr)
        for (auto& v : voices)
            if (v.isActive() && (best == nullptr || v.age < best->age))
                best = &v;
    return best != nullptr ? *best : voices[0];
}

void SynthEngine::noteOn (int note, float velocity, const EngineParams& p)
{
    const bool anyHeld = ! held.isEmpty();
    held.removeFirstMatchingValue (note);
    held.add (note);

    if (p.porLeg && anyHeld)
    {
        for (auto& v : voices)
            if (v.isActive() && v.keyDown)
            {
                v.retarget (note);
                lastNote = note;
                return;
            }
    }

    float from = (float) note;
    if (p.porOn && lastNote >= 0 && (p.porMode == 0 || anyHeld))
        from = (float) note - (float) (note - lastNote) * p.porAmt;

    allocate (p.porLeg ? 1 : p.voices).start (note, velocity, from, p, ++counter);
    lastNote = note;
}

void SynthEngine::noteOff (int note, const EngineParams& p)
{
    held.removeFirstMatchingValue (note);
    for (auto& v : voices)
    {
        if (! v.isActive() || ! v.keyDown || v.midiNote != note) continue;

        if (p.porLeg && ! held.isEmpty()) { v.retarget (held.getLast()); lastNote = v.midiNote; }
        else if (pedal)                   { v.keyDown = false; v.pedalHeld = true; }
        else                              v.noteOff (p);
    }
}

void SynthEngine::handle (const juce::MidiMessage& m, const EngineParams& p)
{
    if (m.isNoteOn())           noteOn (m.getNoteNumber(), m.getFloatVelocity(), p);
    else if (m.isNoteOff())     noteOff (m.getNoteNumber(), p);
    else if (m.isPitchWheel())  bend = (float) (m.getPitchWheelValue() - 8192) / 8192.0f * 2.0f;
    else if (m.isAllSoundOff()) { for (auto& v : voices) v.kill(); held.clearQuick(); reverb.reset(); }
    else if (m.isAllNotesOff()) { for (auto& v : voices) v.noteOff (p); held.clearQuick(); pedal = false; }
    else if (m.isController())
    {
        const int cc = m.getControllerNumber();
        const float value = m.getControllerValue() / 127.0f;
        if (cc == 1) wheel = value;
        else if (cc == 11) expression = value;
        else if (cc == 64)
        {
            pedal = m.getControllerValue() >= 64;
            if (! pedal)
                for (auto& v : voices)
                    if (v.pedalHeld) v.noteOff (p);
        }
    }
}

void SynthEngine::renderSegment (float* l, float* r, int n, const EngineParams& target)
{
    while (n > 0)
    {
        const int chunk = juce::jmin (32, n);

        // Suavizado de los parámetros continuos
        const float k = 1.0f - std::exp (-(float) chunk / (0.015f * (float) sr));
        EngineParams p = target;
        auto smooth = [k] (float& state, float& value) { state += (value - state) * k; value = state; };
        smooth (smoothed.mix, p.mix);       smooth (smoothed.fm, p.fm);
        smooth (smoothed.pw, p.pw);         smooth (smoothed.noise, p.noise);
        smooth (smoothed.cutoff, p.cutoff); smooth (smoothed.res, p.res);
        smooth (smoothed.drive, p.drive);   smooth (smoothed.famt, p.famt);
        smooth (smoothed.sublv, p.sublv);   smooth (smoothed.s, p.s);

        for (auto& v : voices)
            v.render (l, r, chunk, p, bend, wheel);

        l += chunk; r += chunk; n -= chunk;
    }
}

void SynthEngine::process (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi, const EngineParams& p)
{
    buffer.clear();
    const int total = buffer.getNumSamples();
    auto* l = buffer.getWritePointer (0);
    auto* r = buffer.getWritePointer (1);

    if (first) { smoothed = p; first = false; }

    int done = 0;
    for (const auto meta : midi)
    {
        const int at = juce::jlimit (done, total, meta.samplePosition);
        renderSegment (l + done, r + done, at - done, p);
        done = at;
        handle (meta.getMessage(), p);
    }
    renderSegment (l + done, r + done, total - done, p);

    reverb.process (l, r, total, p);

    const float target = juce::Decibels::decibelsToGain (p.volume, -59.9f) * p.level * expression;
    const float k = 1.0f - std::exp (-1.0f / (0.01f * (float) sr));
    for (int i = 0; i < total; ++i)
    {
        outGain += (target - outGain) * k;
        l[i] = softLimit (l[i] * outGain);
        r[i] = softLimit (r[i] * outGain);
    }

    int count = 0;
    for (auto& v : voices) if (v.isActive()) ++count;
    active = count;
}
