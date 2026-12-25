#include "PluginEditor.h"

namespace
{
const juce::Rectangle<float> view (76.0f, 195.0f, 1622.0f, 497.0f);
const float knobX[] { 306.0f, 624.0f, 914.0f, 1193.0f, 1513.0f };
constexpr float knobY = 461.0f, knobBox = 220.0f;
const juce::Colour light (0xffa55cff), accent (0xff7a1fe6), panel (0xff1f0a40);

// Ángulo desde las 12 en sentido horario. Sigue los números de la imagen:
// 0 abajo, 3 a -60°, 6 arriba, 9 a +60°, 12 a +120°.
float angleFor (float v)
{
    const float degrees = v <= 3.0f ? 180.0f + 40.0f * v : 300.0f + 20.0f * (v - 3.0f);
    return juce::degreesToRadians (degrees);
}

juce::Point<float> polar (float cx, float cy, float r, float a)
{
    return { cx + r * std::sin (a), cy - r * std::cos (a) };
}

void text (juce::Graphics& g, const char* t, float cx, float cy, float size)
{
    g.setFont (juce::Font (juce::FontOptions (size, juce::Font::bold)));
    g.drawText (t, juce::Rectangle<float> (220.0f, size * 1.4f).withCentre ({ cx, cy }),
                juce::Justification::centred, false);
}

void drawLogo (juce::Graphics& g)
{
    juce::Path p;
    auto bowl = [&p] (float x) { p.addRoundedRectangle (x, 253.5f, 49.0f, 34.0f, 11.0f); };
    auto e = [&p] (float x)
    {
        p.startNewSubPath (x, 270.5f);
        p.lineTo (x + 49.0f, 270.5f);
        p.lineTo (x + 49.0f, 264.0f);
        p.quadraticTo (x + 49.0f, 253.5f, x + 38.0f, 253.5f);
        p.lineTo (x + 11.0f, 253.5f);
        p.quadraticTo (x, 253.5f, x, 264.0f);
        p.lineTo (x, 276.0f);
        p.quadraticTo (x, 287.5f, x + 11.0f, 287.5f);
        p.lineTo (x + 48.0f, 287.5f);
    };

    p.addRoundedRectangle (721.0f, 253.5f, 50.0f, 29.0f, 10.0f);     // g
    p.startNewSubPath (771.0f, 275.0f);
    p.lineTo (771.0f, 288.0f);
    p.quadraticTo (771.0f, 298.0f, 759.0f, 298.0f);
    p.lineTo (723.0f, 298.0f);
    e (793.0f);
    bowl (862.0f);                                                    // b
    p.startNewSubPath (862.0f, 238.0f);
    p.lineTo (862.0f, 270.0f);
    e (933.0f);
    bowl (1004.0f);                                                   // q
    p.startNewSubPath (1053.0f, 270.0f);
    p.lineTo (1053.0f, 302.0f);

    g.strokePath (p, juce::PathStrokeType (11.0f, juce::PathStrokeType::curved,
                                           juce::PathStrokeType::butt));
}
}

GebeqEditor::Knob::Knob()
{
    setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
    setMouseDragSensitivity (220);
    setDoubleClickReturnValue (true, 0.0);
    setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
}

void GebeqEditor::Knob::paint (juce::Graphics& g)
{
    g.addTransform (juce::AffineTransform::scale ((float) getWidth() / knobBox));
    const float c = knobBox * 0.5f;
    auto disc = [&] (float r) { return juce::Rectangle<float> (2 * r, 2 * r).withCentre ({ c, c }); };

    g.setColour (juce::Colour (0xff0c0318));
    g.fillEllipse (disc (95.0f));
    g.setGradientFill ({ juce::Colour (0xff2c1550), c - 60, c - 70,
                         juce::Colour (0xff10061f), c + 50, c + 70, true });
    g.fillEllipse (disc (84.0f));
    g.setColour (juce::Colour (0xff3a1d68));
    g.drawEllipse (disc (78.0f), 2.0f);

    const float a = angleFor ((float) getValue());
    g.setColour (light);
    g.drawLine ({ polar (c, c, 39.0f, a), polar (c, c, 76.0f, a) }, 0.01f);
    juce::Path marker;
    marker.startNewSubPath (polar (c, c, 39.0f, a));
    marker.lineTo (polar (c, c, 76.0f, a));
    g.strokePath (marker, juce::PathStrokeType (13.0f, juce::PathStrokeType::curved,
                                                juce::PathStrokeType::rounded));
}

GebeqEditor::Toggle::Toggle (const juce::String& label, bool crosshair)
    : juce::Button (label), isCrosshair (crosshair)
{
    setClickingTogglesState (true);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

// Se dibuja en una caja de 240x80 (coordenadas de la referencia).
void GebeqEditor::Toggle::paintButton (juce::Graphics& g, bool over, bool)
{
    g.addTransform (juce::AffineTransform::scale ((float) getWidth() / 240.0f));
    const juce::Rectangle<float> box (7.0f, 7.0f, 66.0f, 64.0f);
    const bool on = getToggleState();

    if (on)
        for (int i = 4; i > 0; --i)
        {
            g.setColour (juce::Colour (0xff8a1fff).withAlpha (0.09f));
            g.drawRoundedRectangle (box, 10.0f, 3.0f * (float) i);
        }
    g.setColour (juce::Colour (on ? 0xff5a00d6 : 0xff2a1056).brighter (over ? 0.15f : 0.0f));
    g.fillRoundedRectangle (box, 10.0f);
    g.setColour (juce::Colour (on ? 0xffa55cff : 0xff5a2a9c));
    g.drawRoundedRectangle (box, 10.0f, 4.0f);

    g.setColour (on ? juce::Colour (0xffeadcff) : light);
    const float x = box.getCentreX(), y = box.getCentreY();
    juce::Path icon;
    if (isCrosshair)
    {
        icon.addEllipse (x - 11, y - 11, 22, 22);
        for (float a = 0; a < 6.0f; a += juce::MathConstants<float>::halfPi)
        {
            icon.startNewSubPath (polar (x, y, 6.0f, a));
            icon.lineTo (polar (x, y, 17.0f, a));
        }
    }
    else
    {
        icon.startNewSubPath (x - 18, y + 8);
        icon.lineTo (x - 10, y + 8);
        icon.lineTo (x - 4, y - 8);
        icon.lineTo (x + 4, y - 8);
        icon.lineTo (x + 10, y + 8);
        icon.lineTo (x + 18, y + 8);
    }
    g.strokePath (icon, juce::PathStrokeType (3.0f));

    g.setColour (light);
    g.setFont (juce::Font (juce::FontOptions (28.0f, juce::Font::bold)));
    g.drawText (getName(), juce::Rectangle<float> (95.0f, 19.0f, 145.0f, 36.0f),
                juce::Justification::centredLeft, false);
}

GebeqEditor::GebeqEditor (GebeqProcessor& p) : AudioProcessorEditor (p), processor (p)
{
    const char* ids[] { "low", "mid", "high", "brigth", "gain" };
    for (size_t i = 0; i < 5; ++i)
    {
        addAndMakeVisible (knobs[i]);
        knobs[i].setTitle (juce::String (ids[i]).toUpperCase());
        attachments[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
            p.state, ids[i], knobs[i]);
    }
    addAndMakeVisible (hpfButton);
    addAndMakeVisible (autoButton);
    hpfAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.state, "hpf", hpfButton);
    autoAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.state, "autogain", autoButton);

    setResizable (true, true);
    setResizeLimits (811, 249, 1622, 497);
    getConstrainer()->setFixedAspectRatio (view.getWidth() / view.getHeight());
    setSize (973, 298);
    timerCallback();
    startTimerHz (30);     // sigue también la automatización de Auto Gain
}

void GebeqEditor::timerCallback()
{
    const bool locked = autoButton.getToggleState();
    if (locked == gainLocked)
        return;
    gainLocked = locked;
    knobs[4].setEnabled (! locked);
    knobs[4].setAlpha (locked ? 0.45f : 1.0f);
    repaint();
}

void GebeqEditor::resized()
{
    const float s = (float) getWidth() / view.getWidth();
    auto place = [s] (juce::Rectangle<float> r)
    {
        return ((r - view.getPosition()) * s).toNearestInt();
    };
    for (size_t i = 0; i < 5; ++i)
        knobs[i].setBounds (place (juce::Rectangle<float> (knobBox, knobBox).withCentre ({ knobX[i], knobY })));
    hpfButton.setBounds (place ({ 197.0f, 280.0f, 240.0f, 80.0f }));
    autoButton.setBounds (place ({ 1356.0f, 280.0f, 240.0f, 80.0f }));
    hpfButton.toFront (false);
    autoButton.toFront (false);
}

void GebeqEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black);
    g.addTransform (juce::AffineTransform::translation (-view.getX(), -view.getY())
                        .scaled ((float) getWidth() / view.getWidth()));

    const juce::Rectangle<float> body (99.0f, 219.0f, 1576.0f, 449.0f);
    for (int i = 5; i > 0; --i)    // halo púrpura
    {
        g.setColour (accent.withAlpha (0.05f));
        g.drawRoundedRectangle (body, 46.0f, 8.0f + 5.0f * (float) i);
    }
    g.setColour (panel);
    g.fillRoundedRectangle (body, 46.0f);
    g.setColour (juce::Colour (0xff8a2cf0));
    g.drawRoundedRectangle (body, 46.0f, 9.0f);

    for (auto pos : { juce::Point<float> (144, 263), { 1630, 263 }, { 144, 624 }, { 1630, 624 } })
    {
        auto ring = [&] (float r, juce::Colour col)
        {
            g.setColour (col);
            g.fillEllipse (juce::Rectangle<float> (2 * r, 2 * r).withCentre (pos));
        };
        ring (25.0f, juce::Colour (0xff0e0320));
        ring (19.0f, juce::Colour (0xff43168a));
        ring (9.0f,  juce::Colour (0xff12042a));
    }

    g.setColour (accent);
    g.fillRoundedRectangle (190.0f, 265.0f, 487.0f, 8.0f, 4.0f);
    g.fillRoundedRectangle (1104.0f, 265.0f, 483.0f, 8.0f, 4.0f);
    g.setColour (light);
    drawLogo (g);

    const char* names[] { "low", "mid", "high", "brigth", "gain" };
    const float deg135 = juce::degreesToRadians (135.0f);

    for (int i = 0; i < 5; ++i)
    {
        const float x = knobX[i];
        const float alpha = (i == 4 && gainLocked) ? 0.45f : 1.0f;
        juce::Path arc;
        arc.addCentredArc (x, knobY, 103.0f, 103.0f, 0.0f, -deg135, deg135, true);
        g.setGradientFill ({ juce::Colour (0xff9b40ff).withAlpha (alpha), x - 103, knobY,
                             juce::Colour (0xff4d129c).withAlpha (alpha), x + 103, knobY, false });
        g.strokePath (arc, juce::PathStrokeType (11.0f, juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));
        g.setColour (accent.withAlpha (alpha));
        for (float d : { -90.0f, -30.0f, 30.0f, 90.0f })
        {
            const float a = juce::degreesToRadians (d);
            g.drawLine ({ polar (x, knobY, 105.0f, a), polar (x, knobY, 116.0f, a) }, 5.0f);
        }

        g.setColour (light.withAlpha (alpha));
        if (i != 0) text (g, "6", x, 338.0f, 36.0f);      // en low ese sitio es del HPF
        text (g, "3",  x - 117.0f, 397.0f, 36.0f);
        text (g, "9",  x + 114.0f, 397.0f, 36.0f);
        text (g, "12", x + 124.0f, 524.0f, 36.0f);
        text (g, "0",  x,          573.0f, 36.0f);
        text (g, names[i], x,      620.0f, 48.0f);
    }
}
