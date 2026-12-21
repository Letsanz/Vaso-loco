#pragma once
#include "PluginProcessor.h"

using APVTS = juce::AudioProcessorValueTreeState;

//==============================================================================
class PedalLookAndFeel : public juce::LookAndFeel_V4
{
public:
    PedalLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float sliderPos,
                           float minPos, float maxPos, juce::Slider::SliderStyle, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
};

//==============================================================================
// Perilla negra con indicador blanco (estilo pedal) + etiqueta
class ParamKnob : public juce::Component
{
public:
    ParamKnob (APVTS& apvts, const juce::String& paramID, const juce::String& text,
               float labelSize = 15.0f, int labelHeight = 30);
    void resized() override;
    juce::Slider slider;
    juce::Label label;
private:
    int labelH;
    std::unique_ptr<APVTS::SliderAttachment> attachment;
};

// Palanca de 3 posiciones (arriba / centro / abajo) enlazada a un parámetro de opciones
class ChoiceSwitch3 : public juce::Component
{
public:
    ChoiceSwitch3 (APVTS& apvts, const juce::String& paramID);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
private:
    void step (int delta);
    juce::RangedAudioParameter& param;
    int pos = 1;
    juce::ParameterAttachment att;
};

// Pedal de pie con LED azul
class FootSwitch : public juce::Component
{
public:
    FootSwitch (APVTS& apvts, const juce::String& paramID, const juce::String& text, bool ledWhenOff = false);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
private:
    juce::RangedAudioParameter& param;
    juce::String caption;
    bool invertLed;
    bool on = false;
    juce::ParameterAttachment att;
};

// Botón con LED (on/off) enlazado a un parámetro booleano
class ParamToggle : public juce::ToggleButton
{
public:
    ParamToggle (APVTS& apvts, const juce::String& paramID, const juce::String& text);
private:
    std::unique_ptr<APVTS::ButtonAttachment> att;
};

//==============================================================================
class PedalPage : public juce::Component
{
public:
    explicit PedalPage (APVTS&);
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    juce::Image bg;
    ParamKnob master, blend, level, drive, bass, lomid, himid, treble;
    ChoiceSwitch3 attack, grunt, lomidf, himidf;
    FootSwitch dist, byp;
    juce::ComboBox modeBox;
    std::unique_ptr<APVTS::ComboBoxAttachment> modeAtt;
};

class FxPage : public juce::Component
{
public:
    explicit FxPage (APVTS&);
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    struct Panel
    {
        juce::String title;
        juce::Rectangle<int> bounds;
        std::unique_ptr<ParamToggle> power, extra;
        std::vector<std::unique_ptr<ParamKnob>> knobs;
    };
    Panel& addPanel (APVTS&, const juce::String& title, const juce::String& onId,
                     std::vector<std::pair<juce::String, juce::String>> knobs,
                     const juce::String& extraId = {}, const juce::String& extraText = {});
    std::vector<std::unique_ptr<Panel>> panels;
};

class CabPage : public juce::Component
{
public:
    explicit CabPage (APVTS&);
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    juce::Rectangle<int> cabRect, eqRect;
    ParamToggle cabOn, reflex, eqOn;
    juce::ComboBox modelBox;
    std::unique_ptr<APVTS::ComboBoxAttachment> modelAtt;
    ParamKnob mic, tweeter, sub, hpf, lpf;
    juce::Slider faders[9];
    juce::Label dbLabels[9], hzLabels[9];
    std::unique_ptr<APVTS::SliderAttachment> faderAtt[9];
};

//==============================================================================
class VasoLocoEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit VasoLocoEditor (VasoLocoProcessor&);
    ~VasoLocoEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override;
    void showPage (int);

    VasoLocoProcessor& processor;
    PedalLookAndFeel laf;
    juce::TextButton tabs[3];
    juce::TextButton prevBtn { "<" }, nextBtn { ">" };
    juce::ComboBox presetBox;
    PedalPage pedalPage;
    FxPage fxPage;
    CabPage cabPage;
    ParamKnob inK, gateK, outK, trK;
    ParamToggle lockBtn;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VasoLocoEditor)
};
