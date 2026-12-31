#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

struct Preset
{
    juce::String name, category, values;   // values: XML para presets de usuario
    bool factory = true;
};

class PresetManager
{
public:
    static juce::StringArray categories();

    explicit PresetManager (juce::AudioProcessorValueTreeState&);

    const std::vector<Preset>& all() const { return presets; }
    juce::String currentName() const;
    int currentIndex() const;

    void load (int index);
    void step (int delta);
    void restore();                                   // recarga el preset actual
    bool saveAs (const juce::String& name);
    bool save();                                      // falso si es de fábrica
    bool rename (const juce::String& newName);
    bool remove();
    bool isFavourite (const juce::String& name) const { return favourites.contains (name); }
    void toggleFavourite (const juce::String& name);

private:
    void refresh();
    void setCurrent (const juce::String& name);
    juce::File folder() const;
    juce::File fileFor (const juce::String& name) const;
    bool nameTaken (const juce::String& name) const;

    juce::AudioProcessorValueTreeState& state;
    std::vector<Preset> presets;
    juce::StringArray favourites;
};
