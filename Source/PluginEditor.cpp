#include "PluginEditor.h"

using namespace juce;

namespace
{
    const Colour kLabel   = Colour (0xffcfd1d4);
    const Colour kLedBlue = Colour (0xff3d86ff);

    Font ui (float size, bool bold = false)
    {
        return Font (FontOptions (size, bold ? Font::bold : Font::plain)).withExtraKerningFactor (0.10f);
    }

    // Panel metálico oscuro con bisel plateado (como el pedal de la imagen)
    Image makePanelImage (int w, int h)
    {
        Image img (Image::ARGB, jmax (1, w), jmax (1, h), true);
        Graphics g (img);
        const auto full = Rectangle<float> (0.f, 0.f, (float) w, (float) h);

        g.setGradientFill (ColourGradient (Colour (0xffe6e8ea), 0.f, 0.f, Colour (0xff6f7277), 0.f, (float) h, false));
        g.fillRoundedRectangle (full.reduced (1.f), 24.f);

        auto inner = full.reduced (10.f, 9.f);
        g.setGradientFill (ColourGradient (Colour (0xff3d3e41), 0.f, inner.getY(), Colour (0xff232427), 0.f, inner.getBottom(), false));
        g.fillRoundedRectangle (inner, 18.f);

        // brillo suave arriba-izquierda
        g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.08f), inner.getX() + 80.f, inner.getY() + 20.f,
                                           Colours::transparentWhite, inner.getX() + 520.f, inner.getY() + 300.f, true));
        g.fillRoundedRectangle (inner, 18.f);

        // textura cepillada
        Graphics::ScopedSaveState ss (g);
        Path clip; clip.addRoundedRectangle (inner, 18.f);
        g.reduceClipRegion (clip);
        for (int y = (int) inner.getY(); y < (int) inner.getBottom(); y += 2)
        {
            g.setColour (Colours::white.withAlpha (((y * 37) % 7) / 7.f * 0.035f));
            g.drawHorizontalLine (y, inner.getX(), inner.getRight());
        }
        return img;
    }

    void drawCached (Graphics& g, Image& cache, Component& c)
    {
        if (cache.isNull() || cache.getWidth() != c.getWidth() || cache.getHeight() != c.getHeight())
            cache = makePanelImage (c.getWidth(), c.getHeight());
        g.drawImageAt (cache, 0, 0);
    }

    void drawPanelBox (Graphics& g, Rectangle<int> r)
    {
        auto f = r.toFloat();
        g.setColour (Colours::black.withAlpha (0.35f));
        g.fillRoundedRectangle (f, 10.f);
        g.setColour (Colour (0xff55575c));
        g.drawRoundedRectangle (f, 10.f, 1.2f);
    }

    void drawLed (Graphics& g, float cx, float cy, float d, bool on)
    {
        if (on)
        {
            g.setGradientFill (ColourGradient (kLedBlue.withAlpha (0.55f), cx, cy, Colours::transparentBlack, cx + d * 1.4f, cy, true));
            g.fillEllipse (cx - d * 1.4f, cy - d * 1.4f, d * 2.8f, d * 2.8f);
        }
        g.setColour (Colours::black.withAlpha (0.8f));
        g.fillEllipse (cx - d * 0.6f, cy - d * 0.6f, d * 1.2f, d * 1.2f);
        g.setGradientFill (ColourGradient (on ? Colour (0xff9fc3ff) : Colour (0xff1a2433), cx - d * 0.2f, cy - d * 0.3f,
                                           on ? kLedBlue : Colour (0xff0b111a), cx + d * 0.4f, cy + d * 0.5f, true));
        g.fillEllipse (cx - d * 0.5f, cy - d * 0.5f, d, d);
    }
}

//==============================================================================
PedalLookAndFeel::PedalLookAndFeel()
{
    setColour (ComboBox::backgroundColourId, Colour (0xff17181a));
    setColour (ComboBox::textColourId, kLabel);
    setColour (ComboBox::outlineColourId, Colour (0xff55575c));
    setColour (ComboBox::arrowColourId, kLabel);
    setColour (PopupMenu::backgroundColourId, Colour (0xff17181a));
    setColour (PopupMenu::textColourId, kLabel);
    setColour (PopupMenu::highlightedBackgroundColourId, Colour (0xff3a3d44));
    setColour (PopupMenu::highlightedTextColourId, Colours::white);
    setColour (TextButton::buttonColourId, Colour (0xff17181a));
    setColour (TextButton::buttonOnColourId, Colour (0xff3a3d44));
    setColour (TextButton::textColourOffId, Colour (0xff9a9da3));
    setColour (TextButton::textColourOnId, Colours::white);
    setColour (Slider::thumbColourId, Colours::white);
}

void PedalLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                                         float a0, float a1, Slider&)
{
    auto b = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (2.f);
    const float d = jmin (b.getWidth(), b.getHeight());
    const auto c = b.getCentre();
    const float r = d * 0.5f;

    // sombra
    g.setColour (Colours::black.withAlpha (0.55f));
    g.fillEllipse (c.x - r * 0.96f, c.y - r * 0.80f, d * 0.96f, d * 0.96f);

    // falda del knob (cuerpo negro brillante)
    g.setGradientFill (ColourGradient (Colour (0xff4b4b4e), c.x - r * 0.45f, c.y - r * 0.55f,
                                       Colour (0xff040404), c.x + r * 0.6f, c.y + r * 0.7f, true));
    g.fillEllipse (c.x - r, c.y - r, d, d);

    // estrías
    if (r > 26.f)
        for (int i = 0; i < 40; ++i)
        {
            const float a = (float) i / 40.f * MathConstants<float>::twoPi;
            g.setColour (Colours::white.withAlpha (i % 2 ? 0.05f : 0.015f));
            g.drawLine (c.x + std::sin (a) * r * 0.80f, c.y - std::cos (a) * r * 0.80f,
                        c.x + std::sin (a) * r * 0.97f, c.y - std::cos (a) * r * 0.97f, 1.2f);
        }
    g.setColour (Colour (0xff6c6c70).withAlpha (0.8f));
    g.drawEllipse (c.x - r, c.y - r, d, d, 1.2f);

    // cara superior
    const float rt = r * 0.74f;
    g.setGradientFill (ColourGradient (Colour (0xff343437), c.x - rt * 0.4f, c.y - rt * 0.6f,
                                       Colour (0xff070707), c.x + rt * 0.7f, c.y + rt * 0.8f, true));
    g.fillEllipse (c.x - rt, c.y - rt, rt * 2.f, rt * 2.f);
    g.setColour (Colour (0xff0b0b0b));
    g.drawEllipse (c.x - rt, c.y - rt, rt * 2.f, rt * 2.f, 1.5f);

    // reflejo
    Path gloss;
    gloss.addCentredArc (c.x, c.y, r * 0.88f, r * 0.88f, 0.f, -2.5f, -0.7f, true);
    g.setColour (Colours::white.withAlpha (0.20f));
    g.strokePath (gloss, PathStrokeType (jmax (1.5f, r * 0.05f), PathStrokeType::curved, PathStrokeType::rounded));

    // indicador blanco
    const float ang = a0 + pos * (a1 - a0);
    Path p;
    const float wd = jmax (2.2f, r * 0.075f);
    p.addRoundedRectangle (-wd * 0.5f, -r * 0.98f, wd, r * 0.78f, wd * 0.5f);
    g.setColour (Colours::white);
    g.fillPath (p, AffineTransform::rotation (ang).translated (c.x, c.y));
}

void PedalLookAndFeel::drawLinearSlider (Graphics& g, int x, int y, int w, int h, float sliderPos,
                                         float, float, Slider::SliderStyle, Slider&)
{
    const float cx = (float) x + (float) w * 0.5f;
    // ranura
    g.setColour (Colour (0xff0a0a0b));
    g.fillRoundedRectangle (cx - 3.f, (float) y + 4.f, 6.f, (float) h - 8.f, 3.f);
    g.setColour (Colour (0xff5b5d62));
    g.drawRoundedRectangle (cx - 3.f, (float) y + 4.f, 6.f, (float) h - 8.f, 3.f, 1.f);
    for (int i = 0; i <= 8; ++i)
    {
        const float ty = (float) y + 6.f + (float) i / 8.f * ((float) h - 12.f);
        g.setColour (Colour (i == 4 ? 0xffdfe1e4 : 0xff7d8086));
        g.drawLine (cx - 15.f, ty, cx - 8.f, ty, i == 4 ? 1.6f : 1.f);
        g.drawLine (cx + 8.f, ty, cx + 15.f, ty, i == 4 ? 1.6f : 1.f);
    }
    // cursor negro con línea blanca
    auto cap = Rectangle<float> (34.f, 40.f).withCentre ({ cx, sliderPos });
    g.setColour (Colours::black.withAlpha (0.55f));
    g.fillRoundedRectangle (cap.translated (1.5f, 3.f), 4.f);
    g.setGradientFill (ColourGradient (Colour (0xff3d3d40), cap.getX(), cap.getY(), Colour (0xff070707), cap.getX(), cap.getBottom(), false));
    g.fillRoundedRectangle (cap, 4.f);
    g.setColour (Colour (0xff6a6c70));
    g.drawRoundedRectangle (cap, 4.f, 1.f);
    g.setColour (Colours::white);
    g.fillRoundedRectangle (cap.getX() + 4.f, cap.getCentreY() - 1.5f, cap.getWidth() - 8.f, 3.f, 1.5f);
}

void PedalLookAndFeel::drawToggleButton (Graphics& g, ToggleButton& t, bool highlighted, bool)
{
    auto r = t.getLocalBounds().toFloat();
    const bool on = t.getToggleState();
    drawLed (g, r.getX() + 12.f, r.getCentreY(), 10.f, on);
    g.setColour (highlighted ? Colours::white : (on ? Colour (0xffe4e6e9) : Colour (0xff9a9da3)));
    g.setFont (ui (13.f, true));
    g.drawText (t.getButtonText().toUpperCase(), r.withTrimmedLeft (28.f).toNearestInt(), Justification::centredLeft);
}

//==============================================================================
ParamKnob::ParamKnob (APVTS& a, const String& id, const String& text, float labelSize, int labelHeight)
    : labelH (labelHeight)
{
    slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters (1.25f * MathConstants<float>::pi, 2.75f * MathConstants<float>::pi, true);
    slider.setMouseDragSensitivity (250);
    slider.setPopupDisplayEnabled (true, false, nullptr);
    addAndMakeVisible (slider);

    label.setText (text.toUpperCase(), dontSendNotification);
    label.setJustificationType (Justification::centred);
    label.setFont (ui (labelSize));
    label.setColour (Label::textColourId, kLabel);
    label.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (label);

    attachment = std::make_unique<APVTS::SliderAttachment> (a, id, slider);
    if (auto* p = a.getParameter (id))
        slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
}

void ParamKnob::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromBottom (labelH));
    slider.setBounds (r);
}

//==============================================================================
ChoiceSwitch3::ChoiceSwitch3 (APVTS& a, const String& id)
    : param (*a.getParameter (id)),
      att (param, [this] (float v) { pos = jlimit (0, 2, roundToInt (v)); repaint(); })
{
    att.sendInitialUpdate();
}

void ChoiceSwitch3::step (int delta)
{
    att.setValueAsCompleteGesture ((float) jlimit (0, 2, pos + delta));
}

void ChoiceSwitch3::mouseDown (const MouseEvent& e) { step (e.y < getHeight() / 2 ? -1 : 1); }

void ChoiceSwitch3::mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w)
{
    step (w.deltaY > 0 ? -1 : 1);
}

void ChoiceSwitch3::paint (Graphics& g)
{
    const auto c = getLocalBounds().toFloat().getCentre();
    const float R = jmin ((float) getWidth(), (float) getHeight()) * 0.36f;

    // tuerca hexagonal plateada
    Path hex; hex.addPolygon (c, 6, R, MathConstants<float>::pi / 6.f);
    g.setColour (Colours::black.withAlpha (0.5f));
    g.fillPath (hex, AffineTransform::translation (1.5f, 3.f));
    g.setGradientFill (ColourGradient (Colour (0xfff1f2f3), c.x - R, c.y - R, Colour (0xff7d8085), c.x + R, c.y + R, false));
    g.fillPath (hex);
    g.setColour (Colour (0xff3b3d40));
    g.strokePath (hex, PathStrokeType (1.2f));
    g.setColour (Colour (0xff202124));
    g.fillEllipse (c.x - R * 0.62f, c.y - R * 0.62f, R * 1.24f, R * 1.24f);

    // palanca
    const float L = R * 1.45f;
    if (pos == 1)
    {
        g.setGradientFill (ColourGradient (Colour (0xfff5f6f7), c.x - 8.f, c.y - 8.f, Colour (0xff70747a), c.x + 8.f, c.y + 8.f, true));
        g.fillEllipse (c.x - 10.f, c.y - 10.f, 20.f, 20.f);
        g.setColour (Colour (0xff2a2b2e));
        g.drawEllipse (c.x - 10.f, c.y - 10.f, 20.f, 20.f, 1.2f);
    }
    else
    {
        const float dy = pos == 0 ? -L : L;
        const Point<float> tip (c.x, c.y + dy);
        g.setColour (Colour (0xff2a2b2e));
        g.drawLine (c.x, c.y, tip.x, tip.y, 13.f);
        g.setColour (Colour (0xffb9bcc1));
        g.drawLine (c.x, c.y, tip.x, tip.y, 9.5f);
        g.setColour (Colours::white.withAlpha (0.75f));
        g.drawLine (c.x - 2.f, c.y, tip.x - 2.f, tip.y, 2.5f);
        g.setGradientFill (ColourGradient (Colour (0xffffffff), tip.x - 5.f, tip.y - 5.f, Colour (0xff80848a), tip.x + 6.f, tip.y + 6.f, true));
        g.fillEllipse (tip.x - 8.f, tip.y - 8.f, 16.f, 16.f);
        g.setColour (Colour (0xff2a2b2e));
        g.drawEllipse (tip.x - 8.f, tip.y - 8.f, 16.f, 16.f, 1.f);
    }
}

//==============================================================================
FootSwitch::FootSwitch (APVTS& a, const String& id, const String& text, bool ledWhenOff)
    : param (*a.getParameter (id)), caption (text), invertLed (ledWhenOff),
      att (param, [this] (float v) { on = v > 0.5f; repaint(); })
{
    att.sendInitialUpdate();
}

void FootSwitch::mouseDown (const MouseEvent&) { att.setValueAsCompleteGesture (on ? 0.f : 1.f); }

void FootSwitch::paint (Graphics& g)
{
    const float cx = (float) getWidth() * 0.5f;
    drawLed (g, cx, 16.f, 12.f, invertLed ? ! on : on);

    g.setColour (kLabel);
    g.setFont (ui (19.f));
    g.drawText (caption.toUpperCase(), 0, 42, getWidth(), 26, Justification::centred);

    const float cy = (float) getHeight() - 68.f;
    const float R = 62.f;
    Path hex; hex.addPolygon ({ cx, cy }, 6, R, MathConstants<float>::pi / 6.f);
    g.setColour (Colours::black.withAlpha (0.55f));
    g.fillPath (hex, AffineTransform::translation (2.f, 5.f));
    g.setGradientFill (ColourGradient (Colour (0xfff2f3f4), cx - R, cy - R, Colour (0xff6c7076), cx + R, cy + R, false));
    g.fillPath (hex);
    g.setColour (Colour (0xff35373a));
    g.strokePath (hex, PathStrokeType (1.5f));

    g.setColour (Colour (0xff1d1e20));
    g.fillEllipse (cx - 49.f, cy - 49.f, 98.f, 98.f);
    g.setGradientFill (ColourGradient (Colour (0xfff8f9fa), cx - 38.f, cy - 40.f, Colour (0xff7a7e84), cx + 38.f, cy + 42.f, true));
    g.fillEllipse (cx - 42.f, cy - 42.f, 84.f, 84.f);
    g.setColour (Colour (0xff4a4c50).withAlpha (0.7f));
    for (int i = 1; i <= 3; ++i)
        g.drawEllipse (cx - 42.f + (float) i * 6.f, cy - 42.f + (float) i * 6.f, 84.f - (float) i * 12.f, 84.f - (float) i * 12.f, 0.8f);
}

//==============================================================================
ParamToggle::ParamToggle (APVTS& a, const String& id, const String& text) : ToggleButton (text)
{
    att = std::make_unique<APVTS::ButtonAttachment> (a, id, *this);
}

//==============================================================================
PedalPage::PedalPage (APVTS& a)
    : master (a, "master", "Master"), blend (a, "blend", "Blend"), level (a, "level", "Level"), drive (a, "drive", "Drive"),
      bass (a, "bass", "Bass"), lomid (a, "lomid", "Lo Mids"), himid (a, "himid", "Hi Mids"), treble (a, "treble", "Treble"),
      attack (a, "attack"), grunt (a, "grunt"), lomidf (a, "lomidf"), himidf (a, "himidf"),
      dist (a, "dist", "Distortion"), byp (a, "bypass", "Bypass", true)
{
    for (Component* c : std::initializer_list<Component*> { &master, &blend, &level, &drive, &bass, &lomid, &himid, &treble,
                                                           &attack, &grunt, &lomidf, &himidf, &dist, &byp, &modeBox })
        addAndMakeVisible (c);

    modeBox.addItemList ({ "B7K Ultra", "Vintage Ultra" }, 1);
    modeAtt = std::make_unique<APVTS::ComboBoxAttachment> (a, "mode", modeBox);
}

void PedalPage::resized()
{
    const float sx = (float) getWidth() / 885.f, sy = (float) getHeight() / 625.f;
    auto place = [&] (Component& c, float cx, float cy, float w, float h)
    {
        c.setBounds (roundToInt ((cx - w / 2) * sx), roundToInt ((cy - h / 2) * sy), roundToInt (w * sx), roundToInt (h * sy));
    };
    const float xs[4] = { 187.f, 372.f, 557.f, 743.f };
    ParamKnob* r1[4] = { &master, &blend, &level, &drive };
    ParamKnob* r2[4] = { &bass, &lomid, &himid, &treble };
    for (int i = 0; i < 4; ++i)
    {
        place (*r1[i], xs[i], 85.f + 15.f, 128.f, 158.f);
        place (*r2[i], xs[i], 255.f + 15.f, 128.f, 158.f);
    }
    place (attack, 277.f, 190.f, 70.f, 90.f);
    place (grunt,  651.f, 190.f, 70.f, 90.f);
    place (lomidf, 277.f, 325.f, 70.f, 90.f);
    place (himidf, 651.f, 325.f, 70.f, 90.f);
    place (dist, 187.f, 495.f, 160.f, 190.f);
    place (byp,  743.f, 495.f, 160.f, 190.f);
    modeBox.setBounds (getWidth() / 2 - 70, 14, 140, 26);
}

void PedalPage::paint (Graphics& g)
{
    drawCached (g, bg, *this);
    const float sx = (float) getWidth() / 885.f, sy = (float) getHeight() / 625.f;
    auto text = [&] (const String& s, float cx, float cy, float size, bool bold = false, Colour col = kLabel)
    {
        g.setColour (col);
        g.setFont (ui (size, bold));
        g.drawText (s, Rectangle<float> (cx * sx - 140.f, cy * sy - 12.f, 280.f, 24.f).toNearestInt(), Justification::centred);
    };
    text ("ATTACK",  277, 147, 14);
    text ("GRUNT",   651, 147, 14);
    text ("LO MIDS", 277, 290, 14);
    text ("HI MIDS", 651, 290, 14);

    const char* lo[3] = { "500 Hz", "1 kHz", "250 Hz" };
    const char* hi[3] = { "1.5 kHz", "3 kHz", "750 Hz" };
    for (int i = 0; i < 3; ++i)
    {
        text (lo[i], 277, 380.f + (float) i * 17.f, 12, false, Colour (0xffa3a6ab));
        text (hi[i], 651, 380.f + (float) i * 17.f, 12, false, Colour (0xffa3a6ab));
    }

    // símbolos decorativos de EQ entre filas
    g.setColour (Colour (0xffa3a6ab));
    for (float cx : { 277.f, 651.f })
    {
        Path p;
        p.startNewSubPath ((cx - 14) * sx, 250 * sy);
        p.cubicTo ((cx - 6) * sx, 238 * sy, (cx - 4) * sx, 262 * sy, cx * sx, 250 * sy);
        p.cubicTo ((cx + 4) * sx, 238 * sy, (cx + 6) * sx, 262 * sy, (cx + 14) * sx, 250 * sy);
        g.strokePath (p, PathStrokeType (1.4f));
    }

    text ("VASO LOCO  ULTRA", 463, 537, 27, true, Colour (0xffe1e3e6));
    text ("VASO LOCO AUDIO  -  HECHO EN CHILE", 463, 565, 11, false, Colour (0xff9a9da3));
}

//==============================================================================
FxPage::Panel& FxPage::addPanel (APVTS& a, const String& title, const String& onId,
                                 std::vector<std::pair<String, String>> knobs,
                                 const String& extraId, const String& extraText)
{
    auto p = std::make_unique<Panel>();
    p->title = title;
    p->power = std::make_unique<ParamToggle> (a, onId, title);
    addAndMakeVisible (*p->power);
    for (auto& k : knobs)
    {
        p->knobs.push_back (std::make_unique<ParamKnob> (a, k.first, k.second, 12.f, 24));
        addAndMakeVisible (*p->knobs.back());
    }
    if (extraId.isNotEmpty())
    {
        p->extra = std::make_unique<ParamToggle> (a, extraId, extraText);
        addAndMakeVisible (*p->extra);
    }
    panels.push_back (std::move (p));
    return *panels.back();
}

FxPage::FxPage (APVTS& a)
{
    addPanel (a, "Pre - Compressor", "comp_on", { { "comp_sus", "Sustain" }, { "comp_lvl", "Level" }, { "comp_blend", "Blend" } });
    addPanel (a, "Pre - Auto-Wah", "wah_on", { { "wah_sens", "Sens" }, { "wah_atk", "Attack" }, { "wah_rel", "Release" }, { "wah_mix", "Mix" } });
    addPanel (a, "Pre - Octaver", "oct_on", { { "oct_1", "Oct 1" }, { "oct_2", "Oct 2" }, { "oct_dry", "Dry" } });
    addPanel (a, "Pre - Fuzz", "fuzz_on", { { "fuzz_sus", "Sustain" }, { "fuzz_tone", "Tone" }, { "fuzz_lvl", "Level" }, { "fuzz_blend", "Blend" } });
    addPanel (a, "Post - Chorus", "ch_on", { { "ch_rate", "Rate" }, { "ch_depth", "Depth" }, { "ch_mix", "Mix" } });
    addPanel (a, "Post - Delay", "dl_on", { { "dl_time", "Time" }, { "dl_fb", "Feedback" }, { "dl_mix", "Mix" }, { "dl_tone", "Tone" } },
              "dl_pp", "Ping-Pong");
}

void FxPage::resized()
{
    const int m = 14;
    const int pw = (getWidth() - m * 4) / 3, ph = (getHeight() - m * 3) / 2;
    for (size_t i = 0; i < panels.size(); ++i)
    {
        auto& p = *panels[i];
        p.bounds = { m + (int) (i % 3) * (pw + m), m + (int) (i / 3) * (ph + m), pw, ph };
        p.power->setBounds (p.bounds.getX() + 14, p.bounds.getY() + 10, pw - 120, 28);
        if (p.extra) p.extra->setBounds (p.bounds.getRight() - 120, p.bounds.getBottom() - 34, 110, 26);
        const int cw = 86, ch = 104;
        const int x0 = p.bounds.getX() + (pw - 3 * cw) / 2, y0 = p.bounds.getY() + 52;
        for (size_t k = 0; k < p.knobs.size(); ++k)
            p.knobs[k]->setBounds (x0 + (int) (k % 3) * cw, y0 + (int) (k / 3) * (ch + 6), cw, ch);
    }
}

void FxPage::paint (Graphics& g)
{
    static Image cache;
    drawCached (g, cache, *this);
    for (auto& p : panels) drawPanelBox (g, p->bounds);
}

//==============================================================================
CabPage::CabPage (APVTS& a)
    : cabOn (a, "cab_on", "Cabinet"), reflex (a, "cab_reflex", "Bass Reflex (8x10)"), eqOn (a, "eq_on", "Graphic EQ"),
      mic (a, "cab_mic", "Mic Position", 13.f, 28), tweeter (a, "cab_tweeter", "Tweeter", 13.f, 28),
      sub (a, "cab_sub", "Sub Kick", 13.f, 28),
      hpf (a, "eq_hpf", "High Pass", 12.f, 24), lpf (a, "eq_lpf", "Low Pass", 12.f, 24)
{
    for (Component* c : std::initializer_list<Component*> { &cabOn, &reflex, &eqOn, &modelBox, &mic, &tweeter, &sub, &hpf, &lpf })
        addAndMakeVisible (c);

    modelBox.addItemList ({ "Darkglass-style 2x10", "Darkglass-style 8x10" }, 1);
    modelAtt = std::make_unique<APVTS::ComboBoxAttachment> (a, "cab_model", modelBox);

    const char* hz[9] = { "40", "80", "160", "315", "630", "1.2k", "2.5k", "5k", "10k" };
    for (int i = 0; i < 9; ++i)
    {
        auto& s = faders[i];
        s.setSliderStyle (Slider::LinearVertical);
        s.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
        s.setPopupDisplayEnabled (true, false, nullptr);
        addAndMakeVisible (s);
        faderAtt[i] = std::make_unique<APVTS::SliderAttachment> (a, "eq" + String (i + 1), s);
        s.setDoubleClickReturnValue (true, 0.0);

        auto& d = dbLabels[i];
        d.setJustificationType (Justification::centred);
        d.setFont (ui (12.f));
        d.setColour (Label::textColourId, kLabel);
        d.setInterceptsMouseClicks (false, false);
        addAndMakeVisible (d);
        s.onValueChange = [this, i] { dbLabels[i].setText (String (faders[i].getValue(), 1), dontSendNotification); };
        s.onValueChange();

        auto& h = hzLabels[i];
        h.setText (hz[i], dontSendNotification);
        h.setJustificationType (Justification::centred);
        h.setFont (ui (12.f));
        h.setColour (Label::textColourId, Colour (0xffa3a6ab));
        h.setInterceptsMouseClicks (false, false);
        addAndMakeVisible (h);
    }
}

void CabPage::resized()
{
    const int m = 14;
    cabRect = { m, m, getWidth() - 2 * m, 246 };
    eqRect  = { m, cabRect.getBottom() + m, getWidth() - 2 * m, getHeight() - cabRect.getBottom() - 2 * m };

    cabOn.setBounds (cabRect.getX() + 16, cabRect.getY() + 12, 150, 28);
    modelBox.setBounds (cabRect.getX() + 200, cabRect.getY() + 12, 200, 28);
    reflex.setBounds (cabRect.getX() + 430, cabRect.getY() + 12, 220, 28);
    for (size_t i = 0; i < 3; ++i)
    {
        ParamKnob* k[3] = { &mic, &tweeter, &sub };
        k[i]->setBounds (cabRect.getX() + 70 + (int) i * 250, cabRect.getY() + 56, 130, 170);
    }

    eqOn.setBounds (eqRect.getX() + 16, eqRect.getY() + 12, 170, 28);
    for (int i = 0; i < 9; ++i)
    {
        const int x = eqRect.getX() + 34 + i * 66;
        dbLabels[i].setBounds (x, eqRect.getY() + 46, 54, 20);
        faders[i].setBounds (x, eqRect.getY() + 68, 54, 190);
        hzLabels[i].setBounds (x, eqRect.getY() + 262, 54, 20);
    }
    hpf.setBounds (eqRect.getRight() - 215, eqRect.getY() + 80, 100, 130);
    lpf.setBounds (eqRect.getRight() - 110, eqRect.getY() + 80, 100, 130);
}

void CabPage::paint (Graphics& g)
{
    static Image cache;
    drawCached (g, cache, *this);
    drawPanelBox (g, cabRect);
    drawPanelBox (g, eqRect);
}

//==============================================================================
VasoLocoEditor::VasoLocoEditor (VasoLocoProcessor& p)
    : AudioProcessorEditor (&p), processor (p),
      pedalPage (p.apvts), fxPage (p.apvts), cabPage (p.apvts),
      inK (p.apvts, "input", "Input", 11.f, 18), gateK (p.apvts, "gate", "Gate", 11.f, 18),
      outK (p.apvts, "output", "Output", 11.f, 18), trK (p.apvts, "transpose", "Transpose", 11.f, 18), lockBtn (p.apvts, "glock", "Global Lock")
{
    setLookAndFeel (&laf);
    setSize (885, 759);

    const char* names[3] = { "PREAMP", "FX", "CAB / EQ" };
    for (int i = 0; i < 3; ++i)
    {
        tabs[i].setButtonText (names[i]);
        tabs[i].setClickingTogglesState (true);
        tabs[i].setRadioGroupId (77);
        tabs[i].onClick = [this, i] { showPage (i); };
        addAndMakeVisible (tabs[i]);
    }

    addAndMakeVisible (pedalPage);
    addChildComponent (fxPage);
    addChildComponent (cabPage);

    for (int i = 0; i < processor.getNumPrograms(); ++i)
        presetBox.addItem (processor.getProgramName (i), i + 1);
    presetBox.setSelectedId (processor.getCurrentProgram() + 1, dontSendNotification);
    presetBox.onChange = [this] { if (presetBox.getSelectedId() > 0) processor.applyPreset (presetBox.getSelectedId() - 1); };
    addAndMakeVisible (presetBox);

    auto stepPreset = [this] (int d)
    {
        const int n = processor.getNumPrograms();
        processor.applyPreset ((processor.getCurrentProgram() + d + n) % n);
    };
    prevBtn.onClick = [stepPreset] { stepPreset (-1); };
    nextBtn.onClick = [stepPreset] { stepPreset (1); };
    addAndMakeVisible (prevBtn);
    addAndMakeVisible (nextBtn);

    addAndMakeVisible (inK);
    addAndMakeVisible (gateK);
    addAndMakeVisible (outK);
    addAndMakeVisible (trK);
    addAndMakeVisible (lockBtn);

    tabs[0].setToggleState (true, dontSendNotification);
    showPage (0);
    startTimerHz (5);
}

VasoLocoEditor::~VasoLocoEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void VasoLocoEditor::showPage (int i)
{
    pedalPage.setVisible (i == 0);
    fxPage.setVisible (i == 1);
    cabPage.setVisible (i == 2);
}

void VasoLocoEditor::timerCallback()
{
    const int id = processor.getCurrentProgram() + 1;
    if (presetBox.getSelectedId() != id) presetBox.setSelectedId (id, dontSendNotification);
}

void VasoLocoEditor::paint (Graphics& g)
{
    g.setGradientFill (ColourGradient (Colour (0xff0d1422), 0.f, 0.f, Colour (0xff05080e), 0.f, (float) getHeight(), false));
    g.fillAll();

    g.setColour (Colour (0xff0a0b0d));
    g.fillRect (0, 0, getWidth(), 50);
    g.setColour (Colour (0xff2c2e32));
    g.drawHorizontalLine (50, 0.f, (float) getWidth());
    g.setColour (Colours::white);
    g.setFont (ui (24.f, true));
    g.drawText ("VASO LOCO", 18, 6, 200, 38, Justification::centredLeft);

    g.setColour (Colour (0xff0a0b0d));
    g.fillRect (0, 675, getWidth(), getHeight() - 675);
    g.setColour (Colour (0xff2c2e32));
    g.drawHorizontalLine (675, 0.f, (float) getWidth());
    g.setColour (Colour (0xff7d8086));
    g.setFont (ui (11.f));
    g.drawText ("VASO LOCO ULTRA  v2.1",
                getWidth() - 320, 700, 300, 20, Justification::centredRight);
}

void VasoLocoEditor::resized()
{
    for (int i = 0; i < 3; ++i) tabs[i].setBounds (230 + i * 99, 10, 95, 30);
    prevBtn.setBounds (555, 10, 28, 30);
    presetBox.setBounds (587, 10, 250, 30);
    nextBtn.setBounds (841, 10, 28, 30);

    const auto page = Rectangle<int> (0, 51, getWidth(), 624);
    pedalPage.setBounds (page);
    fxPage.setBounds (page);
    cabPage.setBounds (page);

    inK.setBounds (30, 685, 72, 84);
    gateK.setBounds (112, 685, 72, 84);
    outK.setBounds (194, 685, 72, 84);
    trK.setBounds (276, 685, 72, 84);
    lockBtn.setBounds (376, 705, 150, 28);
}
