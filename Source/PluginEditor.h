#pragma once
#include "PluginProcessor.h"

class DragonLook : public juce::LookAndFeel_V4
{
public:
    DragonLook();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int, int, int, int, float, float, float,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    juce::Font getTextButtonFont (juce::TextButton&, int height) override;
};

class DragonContent;

class DragonEditor : public juce::AudioProcessorEditor
{
public:
    explicit DragonEditor (DragonProcessor&);
    ~DragonEditor() override;
    void resized() override;

private:
    DragonProcessor& processor;
    DragonLook look;
    std::unique_ptr<DragonContent> content;
};
