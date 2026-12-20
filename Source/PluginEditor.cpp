#include "PluginEditor.h"

using namespace juce;

//==============================================================================
void VasoLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                                        float startAngle, float endAngle, Slider&)
{
    auto b = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (3.0f);
    const float d = jmin (b.getWidth(), b.getHeight());
    const auto c = b.getCentre();
    const float r = d * 0.5f;

    // sombra
    g.setColour (Colours::black.withAlpha (0.6f));
    g.fillEllipse (c.x - r + 1.5f, c.y - r + 3.0f, d, d);

    // cuerpo metálico oscuro
    g.setGradientFill (ColourGradient (Colour (0xff4a4a4a), c.x - r * 0.5f, c.y - r * 0.7f,
                                       Colour (0xff0a0a0a), c.x + r * 0.7f, c.y + r * 0.8f, true));
    g.fillEllipse (c.x - r, c.y - r, d, d);

    // aro
    g.setColour (Colour (0xff7a7a7a));
    g.drawEllipse (c.x - r, c.y - r, d, d, 1.3f);
    g.setColour (Colour (0xff1c1c1c));
    g.fillEllipse (c.x - r * 0.72f, c.y - r * 0.72f, d * 0.72f, d * 0.72f);
    g.setGradientFill (ColourGradient (Colour (0xff2e2e2e), c.x, c.y - r * 0.7f,
                                       Colour (0xff101010), c.x, c.y + r * 0.7f, false));
    g.fillEllipse (c.x - r * 0.68f, c.y - r * 0.68f, d * 0.68f, d * 0.68f);

    // marcas de escala
    g.setColour (Colour (0xff8a8a8a));
    for (int i = 0; i <= 10; ++i)
    {
        const float a = startAngle + (float) i / 10.0f * (endAngle - startAngle);
        const float s = std::sin (a), co = -std::cos (a);
        g.drawLine (c.x + s * (r + 1.0f), c.y + co * (r + 1.0f),
                    c.x + s * (r + 4.0f), c.y + co * (r + 4.0f), i % 5 == 0 ? 1.6f : 0.9f);
    }

    // indicador
    const float angle = startAngle + pos * (endAngle - startAngle);
    Path p;
    p.addRoundedRectangle (-1.6f, -r * 0.92f, 3.2f, r * 0.42f, 1.5f);
    g.setColour (Colours::white);
    g.fillPath (p, AffineTransform::rotation (angle).translated (c.x, c.y));
}

void VasoLookAndFeel::drawToggleButton (Graphics& g, ToggleButton& t, bool highlighted, bool)
{
    auto r = t.getLocalBounds().toFloat().reduced (2.0f);
    const bool on = t.getToggleState();
    g.setColour (on ? Colour (0xffd32f2f) : Colour (0xff222222));
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (highlighted ? Colours::white : Colour (0xff8a8a8a));
    g.drawRoundedRectangle (r, 5.0f, 1.2f);
    g.setColour (on ? Colours::white : Colour (0xffaaaaaa));
    g.setFont (Font (FontOptions (13.0f, Font::bold)));
    g.drawText (t.getButtonText(), r.toNearestInt(), Justification::centred);
}

//==============================================================================
VasoLocoEditor::VasoLocoEditor (VasoLocoProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&laf);
    setSize (820, 500);

    for (int i = 0; i < VL::kNumKnobs; ++i)
        setupKnob (knobs[i], i);

    addAndMakeVisible (cabButton);
    cabAttachment = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "cab", cabButton);

    for (int i = 0; i < VL::kNumPresets; ++i)
        presetBox.addItem (VL::kPresets[i].name, i + 1);
    presetBox.setSelectedId (p.getCurrentProgram() + 1, dontSendNotification);
    presetBox.onChange = [this]
    {
        const int id = presetBox.getSelectedId();
        if (id > 0)
        {
            processor.setCurrentProgram (id - 1);
        }
    };
    addAndMakeVisible (presetBox);

    startTimerHz (5);
}

VasoLocoEditor::~VasoLocoEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void VasoLocoEditor::setupKnob (Knob& k, int i)
{
    auto& s = k.slider;
    s.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    s.setRotaryParameters (1.25f * MathConstants<float>::pi, 2.75f * MathConstants<float>::pi, true);
    s.setPopupDisplayEnabled (true, false, this);
    s.setNumDecimalPlacesToDisplay (1);
    s.setDoubleClickReturnValue (true, VL::kKnobs[i].def);
    addAndMakeVisible (s);

    k.label.setText (String (VL::kKnobs[i].name).toUpperCase(), dontSendNotification);
    k.label.setJustificationType (Justification::centred);
    k.label.setFont (Font (FontOptions (11.5f, Font::bold)));
    k.label.setColour (Label::textColourId, Colour (0xffd8d8d8));
    addAndMakeVisible (k.label);

    k.attachment = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, VL::kKnobs[i].id, s);
}

void VasoLocoEditor::timerCallback()
{
    const int id = processor.getCurrentProgram() + 1;
    if (presetBox.getSelectedId() != id)
        presetBox.setSelectedId (id, dontSendNotification);
}

//==============================================================================
void VasoLocoEditor::paint (Graphics& g)
{
    auto bounds = getLocalBounds();

    // fondo
    g.setGradientFill (ColourGradient (Colour (0xff151515), 0, 0, Colour (0xff050505), 0, (float) bounds.getHeight(), false));
    g.fillAll();

    // barra superior
    auto top = bounds.removeFromTop (46).toFloat();
    g.setColour (Colour (0xff0b0b0b));
    g.fillRect (top);
    g.setColour (Colour (0xff2c2c2c));
    g.drawLine (0, 46, (float) getWidth(), 46, 1.0f);
    g.setColour (Colours::white);
    g.setFont (Font (FontOptions (22.0f, Font::bold)));
    g.drawText ("VASO LOCO", 18, 6, 220, 32, Justification::centredLeft);
    g.setColour (Colour (0xff8a8a8a));
    g.setFont (Font (FontOptions (10.0f)));
    g.drawText ("BASS DISTORTION + CAB", 20, 30, 220, 14, Justification::centredLeft);

    // cabezal de amplificador
    auto head = headArea.toFloat();
    g.setColour (Colours::black.withAlpha (0.7f));
    g.fillRoundedRectangle (head.translated (0, 6), 10.0f);
    g.setGradientFill (ColourGradient (Colour (0xff1a1a1a), 0, head.getY(), Colour (0xff000000), 0, head.getBottom(), false));
    g.fillRoundedRectangle (head, 10.0f);
    g.setColour (Colour (0xff3a3a3a));
    g.drawRoundedRectangle (head, 10.0f, 1.5f);

    // panel de controles (franja plateada oscura)
    auto panel = head.reduced (10.0f).removeFromTop (110.0f);
    g.setGradientFill (ColourGradient (Colour (0xff2a2a2a), 0, panel.getY(), Colour (0xff0e0e0e), 0, panel.getBottom(), false));
    g.fillRoundedRectangle (panel, 6.0f);
    g.setColour (Colour (0xff4a4a4a));
    g.drawRoundedRectangle (panel, 6.0f, 1.0f);

    // rejilla
    auto grille = head.reduced (14.0f);
    grille.removeFromTop (124.0f);
    g.setColour (Colour (0xff0a0a0a));
    g.fillRoundedRectangle (grille, 4.0f);
    g.setColour (Colour (0xff1f1f1f));
    for (float yy = grille.getY() + 4.0f; yy < grille.getBottom() - 2.0f; yy += 5.0f)
        g.drawLine (grille.getX() + 3.0f, yy, grille.getRight() - 3.0f, yy, 1.0f);

    // logo central
    g.setColour (Colours::white.withAlpha (0.9f));
    g.setFont (Font (FontOptions (34.0f, Font::bold)));
    g.drawText ("VASO LOCO", grille.toNearestInt(), Justification::centred);
    g.setColour (Colour (0xffd32f2f));
    g.fillEllipse (head.getRight() - 30.0f, head.getY() + 14.0f, 9.0f, 9.0f);

    // etiquetas de bloques
    g.setColour (Colour (0xff8a8a8a));
    g.setFont (Font (FontOptions (10.0f, Font::bold)));
    g.drawText ("INPUT",  22, 390, 90, 14, Justification::centred);
    g.drawText ("OUTPUT", getWidth() - 112, 390, 90, 14, Justification::centred);
}

void VasoLocoEditor::resized()
{
    auto area = getLocalBounds();
    area.removeFromTop (46);

    presetBox.setBounds (getWidth() - 250, 8, 230, 30);

    headArea = Rectangle<int> (120, 80, getWidth() - 240, 300);

    // Fila de 8 perillas dentro del cabezal
    const int order[8] = { 1, 2, 3, 4, 5, 6, 7, 8 }; // gate gain bass mid treble presence blend level
    auto panel = headArea.reduced (10).removeFromTop (110);
    const int cell = panel.getWidth() / 8;
    for (int i = 0; i < 8; ++i)
    {
        auto c = Rectangle<int> (panel.getX() + i * cell, panel.getY() + 6, cell, panel.getHeight() - 6);
        knobs[order[i]].label.setBounds (c.removeFromBottom (18));
        knobs[order[i]].slider.setBounds (c.reduced (4));
    }

    // Input / Output a los costados
    knobs[0].slider.setBounds (20, 300, 90, 90);
    knobs[0].label.setBounds  (20, 405, 90, 18);
    knobs[9].slider.setBounds (getWidth() - 110, 300, 90, 90);
    knobs[9].label.setBounds  (getWidth() - 110, 405, 90, 18);

    // En las perillas laterales el nombre ya va escrito arriba; ocultamos duplicados
    knobs[0].label.setVisible (false);
    knobs[9].label.setVisible (false);

    cabButton.setBounds (getWidth() / 2 - 45, 410, 90, 30);
}
