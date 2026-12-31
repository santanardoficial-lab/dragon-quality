#include "PresetManager.h"

namespace
{
struct Factory { const char* name; const char* cat; const char* values; };

// Solo se indican los valores que difieren del inicial
const Factory factory[] = {
 {"Dragon Pad","Pad","a=0.6 d=1.5 s=80 r=1.8 uni=5 det=18 spread=0.8 cutoff=3500 revOn=1 revWet=0.35"},
 {"Dragon Pad Atmosphere","Pad","w1=1 w2=3 h2=2 a=1.5 s=85 r=3.5 uni=7 det=22 noise=0.05 cutoff=2200 res=0.2 revOn=1 revSize=0.9 revDecay=5 revWet=0.55"},
 {"Dragon Pad Dream","Pad","w1=3 w2=0 h2=2 a=0.9 s=75 r=2.5 uni=3 det=12 vibOn=1 vibRate=4.2 vibDepth=12 vibDelay=0.6 revOn=1 revWet=0.45"},
 {"Dragon Pad Cinematic","Pad","w1=1 w2=2 desb=-12 a=2.0 s=90 r=3.0 uni=7 det=28 cutoff=900 fenv=25 fdec=4 subOn=1 sublv=-10 revOn=1 revSize=0.85 revDecay=4 revWet=0.4"},
 {"Dragon Pad Space","Pad","w1=0 w2=0 h2=3 fm=28 a=1.2 s=70 r=4 uni=5 det=30 spread=1 porOn=1 porTime=0.6 revOn=1 revSize=1 revDecay=7 revWet=0.6 revPre=60"},
 {"Dragon Brass","Brass","a=0.05 d=0.4 s=78 r=0.25 uni=3 det=10 cutoff=1400 fenv=36 fdec=0.6 res=0.15 revOn=1 revWet=0.18"},
 {"Brass Power","Brass","w2=2 desb=-12 a=0.02 d=0.5 s=85 r=0.2 uni=5 det=16 cutoff=2200 fenv=34 drive=0.35 subOn=1 sublv=-12"},
 {"Brass Latino","Brass","a=0.015 d=0.25 s=70 r=0.12 uni=2 det=9 cutoff=2600 fenv=28 fdec=0.18 res=0.2 vibOn=1 vibDelay=0.35 vibRate=5.6 vibDepth=18"},
 {"Brass Festival","Brass","w2=1 desb=12 mix=0.35 a=0.03 s=82 r=0.3 uni=5 det=20 cutoff=3000 fenv=25 revOn=1 revWet=0.25"},
 {"Brass Trompeta","Brass","w1=4 pw=0.3 w2=1 mix=0.4 a=0.04 d=0.3 s=80 r=0.12 cutoff=3200 ftype=0 fenv=18 res=0.3 slope=0 vibOn=1 vibDelay=0.4 vibDepth=22"},
 {"Brass Sinfonica","Brass","a=0.18 d=0.8 s=85 r=0.6 uni=7 det=14 cutoff=1800 fenv=20 fdec=1.2 revOn=1 revSize=0.75 revDecay=2.8 revWet=0.35"},
 {"Brass Imperial","Brass","w2=1 desb=-12 a=0.09 s=90 r=0.5 uni=5 det=12 cutoff=1100 fenv=38 fdec=1.0 drive=0.2 subOn=1 sublv=-9 revOn=1 revWet=0.3"},
 {"Lead Rapido","Leads","a=0.002 d=0.2 s=65 r=0.08 uni=2 det=7 cutoff=5000 fenv=24 fdec=0.12 res=0.25"},
 {"Lead Analogico","Leads","w2=2 desb=-12 mix=0.4 a=0.008 s=75 r=0.2 cutoff=1700 res=0.4 fenv=26 drive=0.25 porOn=1 porTime=0.08 porLeg=1"},
 {"Lead Electrico","Leads","w1=2 w2=1 h2=2 a=0.004 s=80 r=0.18 drive=0.7 cutoff=4200 res=0.3 vibOn=1 vibDelay=0.3 vibDepth=25"},
 {"Lead Saw","Leads","w1=1 w2=1 a=0.005 s=85 r=0.2 uni=5 det=19 spread=0.9 revOn=1 revWet=0.2"},
 {"Lead Square","Leads","w1=2 w2=2 desb=12 mix=0.25 a=0.003 s=80 r=0.12 cutoff=6000"},
 {"Lead Sync","Leads","w1=1 w2=2 h2=3 fm=45 a=0.003 d=0.6 s=70 r=0.2 cutoff=4500 res=0.45 fenv=30 fdec=0.8"},
 {"Lead Vintage","Leads","w1=4 pw=0.22 w2=3 a=0.02 s=75 r=0.3 cutoff=2400 res=0.3 slope=0 vibOn=1 vibDepth=20 porOn=1 porTime=0.12 porMode=1"},
 {"Lead Acido","Leads","w1=1 mix=0 a=0.002 d=0.25 s=40 r=0.08 cutoff=400 res=0.85 fenv=52 fdec=0.22 drive=0.5 porOn=1 porTime=0.09 porLeg=1"},
 {"Lead Dream","Leads","w1=3 w2=1 mix=0.3 a=0.03 s=75 r=0.8 uni=3 det=11 porOn=1 porTime=0.15 revOn=1 revWet=0.4 revDecay=3"},
 {"Lead Digital","Leads","w1=0 w2=2 h2=4 fm=35 a=0.002 d=0.4 s=60 r=0.15"},
 {"Bass Profundo","Bass","w1=1 w2=2 desb=-12 a=0.004 d=0.5 s=70 r=0.12 cutoff=420 fenv=18 subOn=1 sublv=-3 subfc=220"},
 {"Bass Sub","Bass","w1=0 w2=3 desb=-12 mix=0.2 a=0.008 s=95 r=0.15 subOn=1 sublv=0 subfc=160"},
 {"Bass Electro","Bass","w1=2 w2=1 desb=-12 a=0.002 d=0.3 s=55 r=0.1 cutoff=600 res=0.5 fenv=40 fdec=0.18 drive=0.4 subOn=1 sublv=-8"},
 {"Bass Funk","Bass","w1=4 pw=0.28 w2=1 desb=-12 a=0.002 d=0.22 s=25 r=0.09 cutoff=350 res=0.65 fenv=50 fdec=0.14"},
 {"Bass Monster","Bass","w1=1 w2=2 desb=-12 fm=30 uni=3 det=22 spread=0.4 a=0.005 s=85 r=0.18 cutoff=900 res=0.35 drive=0.8 subOn=1 sublv=-4"},
 {"Synth Digital","Synth","w1=2 w2=0 h2=5 fm=22 a=0.003 d=0.5 s=55 r=0.3 revOn=1 revWet=0.2"},
 {"Synth Armonic","Synth","w1=0 w2=0 h1=1 h2=3 mix=0.45 fm=12 a=0.05 d=1 s=75 r=0.8 uni=3 det=8 revOn=1 revWet=0.3"},
 {"Synth Monster","Synth","w1=1 w2=4 h2=2 fm=65 desb=-12 a=0.01 s=80 r=0.35 uni=5 det=35 drive=0.7 cutoff=1500 res=0.55 fenv=30 fdec=0.9"},
 {"Synth Crystal","Synth","w1=0 w2=0 h1=2 h2=7 fm=18 mix=0.2 a=0.002 d=1.6 s=20 r=1.8 uni=3 det=9 revOn=1 revSize=0.8 revWet=0.45"},
 {"Synth Fire","Synth","w1=1 w2=2 desb=7 noise=0.12 a=0.01 s=80 r=0.3 uni=5 det=30 ftype=2 cutoff=1200 res=0.45 fenv=28 famt=0.65 drive=0.6"},
 {"Dragon Piano","Teclados","w1=3 w2=0 h2=2 fm=14 mix=0.25 a=0.002 d=2.2 s=0 r=0.35 cutoff=2500 fenv=22 fdec=0.9 revOn=1 revWet=0.15"},
 {"Dragon Organ","Organ","w1=0 w2=0 h1=1 h2=4 mix=0.4 a=0.008 s=100 r=0.08 subOn=1 sublv=-7 subfc=900 suboct=0 vibOn=1 vibDelay=0 vibRate=6.4 vibDepth=9"},
 {"Dragon Bells","Bells","w1=0 w2=0 h2=7 fm=30 mix=0.12 a=0.001 d=3.5 s=0 r=3.0 revOn=1 revWet=0.4 revDecay=3.5"},
 {"Dragon Electric Piano","Teclados","w1=0 w2=0 h2=1 fm=16 mix=0.15 a=0.003 d=2.8 s=12 r=0.4 uni=2 det=6 revOn=1 revWet=0.18"},
 {"Dragon Strings","Strings","a=0.35 d=1 s=88 r=0.9 uni=7 det=16 spread=0.9 cutoff=4200 slope=0 vibOn=1 vibDelay=0.5 vibDepth=10 revOn=1 revWet=0.35"},
 {"Dragon Violin","Strings","w1=1 w2=4 pw=0.25 mix=0.3 a=0.14 s=90 r=0.3 cutoff=3600 res=0.35 slope=0 vibOn=1 vibDelay=0.28 vibRate=5.8 vibDepth=28 porOn=1 porTime=0.06 porMode=1 revOn=1 revWet=0.22"},
 {"Dragon Cello","Strings","w1=1 w2=2 desb=-12 mix=0.3 a=0.18 s=90 r=0.4 cutoff=1300 res=0.25 slope=0 vibOn=1 vibDelay=0.35 vibRate=5.0 vibDepth=22 revOn=1 revWet=0.25"},
 {"Dragon Choir","Choir","w1=4 pw=0.15 w2=4 a=0.4 s=90 r=1.2 uni=7 det=15 ftype=2 cutoff=850 res=0.4 famt=0.8 slope=0 noise=0.04 vibOn=1 vibDepth=16 revOn=1 revSize=0.85 revWet=0.45"},
 {"Dragon Voice Pad","Choir","w1=4 pw=0.35 w2=3 h2=2 a=0.9 s=82 r=2.2 uni=5 det=12 cutoff=1100 res=0.55 slope=0 vibOn=1 vibDepth=14 revOn=1 revWet=0.5"},
 {"Dragon Cinematic","Synth","w1=1 w2=1 desb=-24 a=1.8 d=3 s=75 r=4 uni=7 det=32 cutoff=500 fenv=40 fdec=6 subOn=1 sublv=-6 suboct=0 revOn=1 revSize=1 revDecay=6 revWet=0.5"},
 {"Dragon Fantasy","Synth","w1=3 w2=0 h2=5 fm=20 a=0.02 d=1.4 s=45 r=2.2 uni=5 det=17 porOn=1 porTime=0.1 revOn=1 revSize=0.9 revDecay=4 revWet=0.5"},
 {"Pad Suave","Pad","w1=3 w2=3 a=0.8 s=85 r=1.6 uni=3 det=9 cutoff=1800 revOn=1 revWet=0.3"},
 {"Pad Orquesta","Pad","w1=1 w2=1 desb=12 mix=0.3 a=0.5 s=88 r=1.4 uni=7 det=18 cutoff=3800 revOn=1 revSize=0.8 revWet=0.4"},
 {"Pad Cinematico","Pad","w1=1 w2=4 desb=-12 a=2.5 s=90 r=3.5 uni=5 det=25 cutoff=700 res=0.3 fenv=35 fdec=7 revOn=1 revDecay=5 revWet=0.45"},
 {"Pad Ambiente","Pad","w1=0 w2=3 h2=3 mix=0.3 a=1.4 s=80 r=3 uni=5 det=14 noise=0.03 revOn=1 revSize=0.95 revDecay=6 revWet=0.6"},
 {"Pad Espacial","Pad","w1=1 w2=0 h2=4 fm=14 a=1.6 s=75 r=4 uni=7 det=26 spread=1 cutoff=2600 res=0.3 susOn=1 susTime=0.5 susRel=4 revOn=1 revWet=0.55 revDecay=6"},
 {"Pad Celestial","Pad","w1=0 w2=3 h1=2 h2=4 a=1.0 s=80 r=3 uni=5 det=11 vibOn=1 vibDepth=10 revOn=1 revSize=0.9 revDecay=5 revWet=0.55"},
 {"Pad Tropical","Pad","w1=2 w2=3 h2=2 a=0.15 d=0.9 s=65 r=1.2 uni=3 det=13 cutoff=2000 res=0.25 fenv=20 vibOn=1 vibRate=4.5 vibDepth=15 revOn=1 revWet=0.3"},
};
}

juce::StringArray PresetManager::categories()
{
    return { "Todos", "Favoritos", "Teclados", "Brass", "Leads", "Pad", "Bass", "Synth", "Organ", "Strings", "Choir", "Bells" };
}

PresetManager::PresetManager (juce::AudioProcessorValueTreeState& s) : state (s)
{
    favourites.addLines (folder().getChildFile ("favoritos.txt").loadFileAsString());
    favourites.removeEmptyStrings();
    refresh();
}

juce::File PresetManager::folder() const
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("BY DRAGON").getChildFile ("DRAGON THREE");
}

juce::File PresetManager::fileFor (const juce::String& name) const
{
    return folder().getChildFile (juce::File::createLegalFileName (name) + ".d3preset");
}

void PresetManager::refresh()
{
    presets.clear();
    for (auto& f : factory) presets.push_back ({ f.name, f.cat, f.values, true });

    auto files = folder().findChildFiles (juce::File::findFiles, false, "*.d3preset");
    files.sort();
    for (auto& file : files)
        if (auto xml = juce::parseXML (file))
            presets.push_back ({ xml->getStringAttribute ("name"), xml->getStringAttribute ("category", "Synth"),
                                 xml->toString(), false });
}

juce::String PresetManager::currentName() const { return state.state.getProperty ("preset", "Dragon Pad").toString(); }
void PresetManager::setCurrent (const juce::String& n) { state.state.setProperty ("preset", n, nullptr); }

int PresetManager::currentIndex() const
{
    const auto name = currentName();
    for (size_t i = 0; i < presets.size(); ++i)
        if (presets[i].name == name) return (int) i;
    return 0;
}

void PresetManager::load (int index)
{
    if (! juce::isPositiveAndBelow (index, (int) presets.size())) return;
    const auto preset = presets[(size_t) index];

    juce::StringPairArray values;
    if (preset.factory)
    {
        for (auto& token : juce::StringArray::fromTokens (preset.values, " ", ""))
            values.set (token.upToFirstOccurrenceOf ("=", false, false), token.fromFirstOccurrenceOf ("=", false, false));
    }
    else if (auto xml = juce::parseXML (preset.values))
    {
        for (auto* e : xml->getChildIterator())
            values.set (e->getStringAttribute ("id"), e->getStringAttribute ("value"));
    }

    // Ajustes globales que un preset no toca
    const juce::StringArray global { "volume", "voices", "octave", "kbvel", "tune", "velsens" };

    for (auto* param : state.processor.getParameters())
        if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (param))
        {
            if (global.contains (p->paramID)) continue;
            const float v = values.containsKey (p->paramID)
                              ? p->convertTo0to1 (values[p->paramID].getFloatValue())
                              : p->getDefaultValue();
            p->setValueNotifyingHost (v);
        }
    setCurrent (preset.name);
}

void PresetManager::step (int delta)
{
    const int n = (int) presets.size();
    load ((currentIndex() + delta + n) % n);
}

void PresetManager::restore() { load (currentIndex()); }

bool PresetManager::nameTaken (const juce::String& name) const
{
    for (auto& p : presets)
        if (p.name.equalsIgnoreCase (name)) return true;
    return fileFor (name).existsAsFile();
}

bool PresetManager::saveAs (const juce::String& rawName)
{
    const auto name = rawName.trim();
    if (name.isEmpty()) return false;
    for (auto& p : presets)
        if (p.factory && p.name.equalsIgnoreCase (name)) return false;

    juce::XmlElement xml ("DRAGONPRESET");
    xml.setAttribute ("name", name);
    xml.setAttribute ("category", presets[(size_t) currentIndex()].category);
    for (auto* param : state.processor.getParameters())
        if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (param))
        {
            auto* e = xml.createNewChildElement ("P");
            e->setAttribute ("id", p->paramID);
            e->setAttribute ("value", (double) p->convertFrom0to1 (p->getValue()));
        }

    folder().createDirectory();
    if (! xml.writeTo (fileFor (name))) return false;
    refresh();
    setCurrent (name);
    return true;
}

bool PresetManager::save()
{
    const auto p = presets[(size_t) currentIndex()];
    return ! p.factory && saveAs (p.name);
}

bool PresetManager::rename (const juce::String& newName)
{
    const auto p = presets[(size_t) currentIndex()];
    const auto name = newName.trim();
    if (p.factory || name.isEmpty() || nameTaken (name)) return false;

    auto xml = juce::parseXML (p.values);
    if (xml == nullptr) return false;
    xml->setAttribute ("name", name);
    if (! xml->writeTo (fileFor (name))) return false;
    fileFor (p.name).deleteFile();
    if (isFavourite (p.name)) { toggleFavourite (p.name); toggleFavourite (name); }
    refresh();
    setCurrent (name);
    return true;
}

bool PresetManager::remove()
{
    const auto p = presets[(size_t) currentIndex()];
    if (p.factory || ! fileFor (p.name).deleteFile()) return false;
    if (isFavourite (p.name)) toggleFavourite (p.name);
    refresh();
    load (0);
    return true;
}

void PresetManager::toggleFavourite (const juce::String& name)
{
    if (favourites.contains (name)) favourites.removeString (name);
    else favourites.add (name);
    folder().createDirectory();
    folder().getChildFile ("favoritos.txt").replaceWithText (favourites.joinIntoString ("\n"));
}
