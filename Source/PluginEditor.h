#pragma once
#include "PluginProcessor.h"

class VasoLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
};

class VasoLocoEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit VasoLocoEditor (VasoLocoProcessor&);
    ~VasoLocoEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    void setupKnob (Knob&, int index);

    VasoLocoProcessor& processor;
    VasoLookAndFeel laf;
    Knob knobs[VL::kNumKnobs];
    juce::ToggleButton cabButton { "CAB" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> cabAttachment;
    juce::ComboBox presetBox;
    juce::Rectangle<int> headArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VasoLocoEditor)
};
