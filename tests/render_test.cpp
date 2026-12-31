#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <cstdio>

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    int failures = 0;
    auto check = [&failures] (bool ok, const juce::String& what)
    { if (! ok) { ++failures; std::printf ("FALLO: %s\n", what.toRawUTF8()); } };

    for (double sr : { 44100.0, 48000.0, 88200.0, 96000.0 })
    {
        DragonProcessor proc;
        proc.prepareToPlay (sr, 256);
        juce::AudioBuffer<float> buf (2, 256);
        const int count = (int) proc.presets.all().size();
        float quietest = 10, loudest = 0;

        for (int i = 0; i < count; ++i)
        {
            if (! proc.presets.all()[(size_t) i].factory) continue;
            proc.presets.load (i);
            proc.prepareToPlay (sr, 256);
            float peak = 0;
            const int blocks = (int) (sr * 3 / 256);
            for (int b = 0; b < blocks; ++b)
            {
                juce::MidiBuffer midi;
                if (b == 0) for (int n : { 48, 60, 64, 67 }) midi.addEvent (juce::MidiMessage::noteOn (1, n, 0.9f), 0);
                if (b == blocks / 2) for (int n : { 48, 60, 64, 67 }) midi.addEvent (juce::MidiMessage::noteOff (1, n), 0);
                proc.processBlock (buf, midi);
                for (int c = 0; c < 2; ++c)
                    for (int s = 0; s < 256; ++s)
                    {
                        const float v = buf.getSample (c, s);
                        check (std::isfinite (v), "NaN en " + proc.presets.currentName());
                        peak = juce::jmax (peak, std::abs (v));
                    }
                if (failures > 20) return 1;
            }
            check (peak > 0.02f && peak <= 1.0f, proc.presets.currentName() + " pico " + juce::String (peak));
            quietest = juce::jmin (quietest, peak);
            loudest = juce::jmax (loudest, peak);
        }
        std::printf ("%.0f Hz: %d presets, picos %.3f a %.3f\n", sr, count, quietest, loudest);
    }

    // 64 voces + guardado y recuperación del estado
    DragonProcessor a;
    a.presets.load (3);
    auto* voices = a.apvts.getParameter ("voices");
    voices->setValueNotifyingHost (1.0f);
    a.prepareToPlay (48000, 512);
    juce::AudioBuffer<float> buf (2, 512);
    juce::MidiBuffer midi;
    for (int n = 20; n < 90; ++n) midi.addEvent (juce::MidiMessage::noteOn (1, n, 0.8f), 0);
    const auto t0 = juce::Time::getMillisecondCounterHiRes();
    for (int b = 0; b < 94; ++b) { a.processBlock (buf, midi); midi.clear(); }
    std::printf ("64 voces (%d activas): 1 s de audio en %.0f ms\n", a.engine.activeVoices(), juce::Time::getMillisecondCounterHiRes() - t0);
    check (a.engine.activeVoices() == 64, "polifonia 64");

    juce::MemoryBlock state;
    a.getStateInformation (state);
    DragonProcessor b;
    b.setStateInformation (state.getData(), (int) state.getSize());
    check (b.presets.currentName() == a.presets.currentName(), "nombre tras recuperar");
    for (auto* id : { "a", "cutoff", "voices", "w1", "revOn" })
        check (std::abs (a.apvts.getRawParameterValue (id)->load() - b.apvts.getRawParameterValue (id)->load()) < 0.01f,
               juce::String ("estado ") + id);

    std::unique_ptr<juce::AudioProcessorEditor> ed (b.createEditor());
    ed->setSize (1352, 1163);
    juce::File out = juce::File::getCurrentWorkingDirectory().getChildFile ("interfaz.png");
    out.deleteFile();
    juce::FileOutputStream stream (out);
    juce::PNGImageFormat().writeImageToStream (ed->createComponentSnapshot (ed->getLocalBounds()), stream);

    std::printf (failures == 0 ? "TODO CORRECTO\n" : "%d fallos\n", failures);
    return failures == 0 ? 0 : 1;
}
