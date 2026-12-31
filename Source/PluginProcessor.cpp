#include "PluginProcessor.h"
#include "PluginEditor.h"

using APF = juce::AudioParameterFloat;
using API = juce::AudioParameterInt;
using APB = juce::AudioParameterBool;
using APC = juce::AudioParameterChoice;

juce::AudioProcessorValueTreeState::ParameterLayout DragonProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    auto F = [&layout] (const char* id, const char* name, float lo, float hi, float def,
                        const char* unit = "", float centre = 0, int decimals = 2)
    {
        juce::NormalisableRange<float> range (lo, hi);
        if (centre > 0) range.setSkewForCentre (centre);
        const auto suffix = juce::String::fromUTF8 (unit);
        auto text = [suffix, decimals] (float v, int) { return juce::String (v, decimals) + suffix; };
        layout.add (std::make_unique<APF> (juce::ParameterID { id, 1 }, name, range, def,
                    juce::AudioParameterFloatAttributes().withStringFromValueFunction (text)));
    };
    auto I = [&layout] (const char* id, const char* name, int lo, int hi, int def)
    { layout.add (std::make_unique<API> (juce::ParameterID { id, 1 }, name, lo, hi, def)); };
    auto B = [&layout] (const char* id, const char* name)
    { layout.add (std::make_unique<APB> (juce::ParameterID { id, 1 }, name, false)); };
    auto C = [&layout] (const char* id, const char* name, juce::StringArray items, int def)
    { layout.add (std::make_unique<APC> (juce::ParameterID { id, 1 }, name, items, def)); };

    const juce::StringArray waves { "Sine", "Saw", "Square", "Triangle", "Pulse", "Noise" };

    F ("a", "Ataque", 0.001f, 8, 0.01f, " s", 0.5f, 3);
    F ("d", "Decay", 0.005f, 8, 0.4f, " s", 0.8f);
    F ("s", "Sustain", 0, 100, 80, "", 0, 0);
    F ("r", "Release", 0.008f, 10, 0.3f, " s", 1.0f);
    I ("h1", "Frecuencia 1", 1, 16, 1);
    I ("h2", "Frecuencia 2", 1, 16, 1);
    F ("fm", "Modulacion", 0, 100, 0, "", 0, 0);
    F ("level", "Nivel Total", 0, 100, 80, "", 0, 0);

    C ("w1", "Onda 1", waves, 1);
    C ("w2", "Onda 2", waves, 1);
    F ("mix", "Mezcla Osc", 0, 1, 0.5f);
    F ("fine", "Afinacion fina", -100, 100, 0, " ct", 0, 0);
    I ("uni", "Unison", 1, 7, 1);
    F ("det", "Detune", 0, 100, 10, " ct", 0, 0);
    F ("spread", "Estereo", 0, 1, 0.6f);
    F ("pw", "Ancho pulso", 0.05f, 0.95f, 0.5f);
    F ("phase", "Fase", 0, 360, 0, "", 0, 0);
    F ("noise", "Ruido", 0, 1, 0);

    B ("subOn", "Sub activado");
    F ("sublv", "Sub nivel", -60, 12, -6, " dB", 0, 1);
    F ("subfc", "Sub frecuencia", 40, 1000, 300, " Hz", 200, 0);
    C ("subw", "Sub onda", { "Sine", "Triangle", "Square" }, 0);
    C ("suboct", "Sub octava", { "-1", "-2" }, 0);

    F ("tune", "Tune", -12, 12, 0, " st", 0, 1);
    I ("desb", "Desb", -24, 24, 0);
    F ("volume", "Volumen", -60, 6, 0, " dB", -12, 1);
    I ("voices", "Voces", 1, 64, 16);
    I ("octave", "Octava", -3, 3, 0);
    F ("velsens", "Sensibilidad velocity", 0, 1, 0.6f);
    F ("kbvel", "Velocity teclado", 0.05f, 1, 0.8f);

    C ("ftype", "Tipo filtro", { "LPF", "HPF", "BPF" }, 0);
    C ("slope", "Pendiente", { "12 dB/oct", "24 dB/oct" }, 1);
    F ("cutoff", "Corte", 20, 20000, 20000, " Hz", 1000, 0);
    F ("res", "Resonancia", 0, 1, 0);
    F ("fenv", "Mod ENV", -100, 100, 0, "", 0, 0);
    F ("fdec", "Decay filtro", 0.01f, 8, 0.5f, " s", 0.8f);
    F ("drive", "Drive", 0, 1, 0);
    F ("famt", "Intensidad filtro", 0, 1, 1);

    B ("vibOn", "Vibrato activado");
    F ("vibRate", "Vibrato rate", 0.1f, 12, 5, " Hz");
    F ("vibDepth", "Vibrato depth", 0, 100, 25, " ct", 0, 0);
    F ("vibDelay", "Vibrato delay", 0, 3, 0.3f, " s");
    F ("vibInt", "Vibrato intensidad", 0, 1, 1);

    B ("susOn", "Sustain FX activado");
    F ("susAmt", "Sustain cantidad", 0, 100, 50, "", 0, 0);
    F ("susTime", "Sustain tiempo", 0, 5, 0.2f, " s");
    F ("susRel", "Sustain release", 0.01f, 10, 1.5f, " s", 1.5f);

    B ("revOn", "Reverb activada");
    F ("revSize", "Tamano sala", 0, 1, 0.6f);
    F ("revDecay", "Reverb decay", 0.2f, 10, 2, " s", 2);
    F ("revPre", "Pre delay", 0, 200, 20, " ms", 0, 0);
    F ("revDamp", "Damping", 0, 1, 0.5f);
    F ("revWet", "Wet", 0, 1, 0.3f);
    F ("revDry", "Dry", 0, 1, 1);

    B ("porOn", "Portamento activado");
    F ("porTime", "Glide time", 0.005f, 2, 0.15f, " s", 0.2f);
    C ("porMode", "Glide mode", { "Siempre", "Solo ligado" }, 0);
    B ("porLeg", "Legato (mono)");
    F ("porAmt", "Glide amount", 0, 1, 1);
    return layout;
}

DragonProcessor::DragonProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "DRAGONTHREE", createLayout()),
      presets (apvts)
{
    presets.load (0);
}

EngineParams DragonProcessor::readParams() const
{
    auto i = [this] (const char* id) { return juce::roundToInt (get (id)); };
    auto b = [this] (const char* id) { return get (id) > 0.5f; };
    EngineParams p;
    p.w1 = i ("w1"); p.w2 = i ("w2"); p.h1 = i ("h1"); p.h2 = i ("h2"); p.uni = i ("uni");
    p.mix = get ("mix"); p.fm = get ("fm") / 100.0f; p.pw = get ("pw"); p.phase = get ("phase");
    p.noise = get ("noise"); p.fine = get ("fine"); p.det = get ("det"); p.spread = get ("spread");
    p.a = get ("a"); p.d = get ("d"); p.s = get ("s") / 100.0f; p.r = get ("r"); p.level = get ("level") / 100.0f;
    p.subOn = b ("subOn"); p.sublv = get ("sublv"); p.subfc = get ("subfc"); p.subw = i ("subw"); p.suboct = i ("suboct");
    p.tune = get ("tune"); p.desb = get ("desb"); p.volume = get ("volume"); p.velsens = get ("velsens");
    p.voices = i ("voices"); p.octave = i ("octave");
    p.ftype = i ("ftype"); p.slope = i ("slope"); p.cutoff = get ("cutoff"); p.res = get ("res");
    p.fenv = get ("fenv"); p.fdec = get ("fdec"); p.drive = get ("drive"); p.famt = get ("famt");
    p.vibOn = b ("vibOn"); p.vibRate = get ("vibRate"); p.vibDepth = get ("vibDepth");
    p.vibDelay = get ("vibDelay"); p.vibInt = get ("vibInt");
    p.susOn = b ("susOn"); p.susAmt = get ("susAmt") / 100.0f; p.susTime = get ("susTime"); p.susRel = get ("susRel");
    p.revOn = b ("revOn"); p.revSize = get ("revSize"); p.revDecay = get ("revDecay"); p.revPre = get ("revPre");
    p.revDamp = get ("revDamp"); p.revWet = get ("revWet"); p.revDry = get ("revDry");
    p.porOn = b ("porOn"); p.porLeg = b ("porLeg"); p.porMode = i ("porMode");
    p.porTime = get ("porTime"); p.porAmt = get ("porAmt");
    return p;
}

void DragonProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    keyboard.processNextMidiBuffer (midi, 0, buffer.getNumSamples(), true);

    // MIDI CC estándar -> parámetros (visibles y grabables en el DAW)
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        if (! m.isController()) continue;
        const char* id = nullptr;
        switch (m.getControllerNumber())
        {
            case 7:  id = "volume"; break;
            case 71: id = "res";    break;
            case 72: id = "r";      break;
            case 73: id = "a";      break;
            case 74: id = "cutoff"; break;
            case 75: id = "d";      break;
            default: break;
        }
        if (id != nullptr)
            apvts.getParameter (id)->setValueNotifyingHost (m.getControllerValue() / 127.0f);
    }

    engine.process (buffer, midi, readParams());
}

void DragonProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void DragonProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* DragonProcessor::createEditor() { return new DragonEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DragonProcessor(); }
