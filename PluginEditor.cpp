#include "PluginEditor.h"

//==============================================================================
juce::Path makeLeafPath()
{
    juce::Path leaf;
    const float angles[] { 0.f, 32.f, -32.f, 62.f, -62.f, 88.f, -88.f };
    const float lens[]   { 1.00f, 0.88f, 0.88f, 0.68f, 0.68f, 0.42f, 0.42f };
    const float widths[] { 0.17f, 0.15f, 0.15f, 0.13f, 0.13f, 0.10f, 0.10f };

    for (int i = 0; i < 7; ++i)
    {
        juce::Path p;
        p.startNewSubPath (0.f, 0.f);
        p.quadraticTo (widths[i], -lens[i] * 0.5f, 0.f, -lens[i]);
        p.quadraticTo (-widths[i], -lens[i] * 0.5f, 0.f, 0.f);
        p.closeSubPath();
        p.applyTransform (juce::AffineTransform::rotation (juce::degreesToRadians (angles[i])));
        leaf.addPath (p);
    }
    leaf.addRectangle (-0.025f, 0.f, 0.05f, 0.38f);
    return leaf;
}

//==============================================================================
MollyLookAndFeel::MollyLookAndFeel()
{
    setColourScheme (juce::LookAndFeel_V4::getMidnightColourScheme());
    setColour (juce::ResizableWindow::backgroundColourId, juce::Colour (0xff030804));
    setColour (juce::Label::textColourId,                 juce::Colours::white.withAlpha (0.7f));
    setColour (juce::Slider::textBoxTextColourId,         juce::Colours::white.withAlpha (0.92f));
    setColour (juce::Slider::textBoxOutlineColourId,      juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId,   juce::Colours::transparentBlack);
    setColour (juce::TextButton::buttonColourId,          juce::Colour (0xff142219));
    setColour (juce::TextButton::textColourOffId,         juce::Colours::white);
    setColour (juce::TextButton::textColourOnId,          juce::Colours::white);
    setColour (juce::ComboBox::backgroundColourId,        juce::Colour (0xff12201a));
    setColour (juce::ComboBox::outlineColourId,           Theme::edge());
    setColour (juce::ComboBox::textColourId,              juce::Colours::white);
    setColour (juce::ComboBox::arrowColourId,             Theme::accent());
    setColour (juce::PopupMenu::backgroundColourId,       juce::Colour (0xff09120c));
    setColour (juce::PopupMenu::textColourId,             juce::Colours::white);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, Theme::accent().darker (0.5f));
    setColour (juce::PopupMenu::highlightedTextColourId,  juce::Colours::white);
}

void MollyLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                         float startAngle, float endAngle, juce::Slider& slider)
{
    auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (6.f);
    const float radius = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);
    const float thick = juce::jmax (4.f, radius * 0.11f);
    const float arcR = radius - thick * 0.5f;
    const bool hot = slider.isMouseOverOrDragging();
    const float t = (float) juce::Time::getMillisecondCounterHiRes() * 0.001f;

    juce::Path track;
    track.addCentredArc (c.x, c.y, arcR, arcR, 0.f, startAngle, endAngle, true);
    g.setColour (juce::Colour (0xff1b2c22));
    g.strokePath (track, juce::PathStrokeType (thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path val;
    val.addCentredArc (c.x, c.y, arcR, arcR, 0.f, startAngle, angle, true);
    if (pos > 0.002f)
    {
        g.setColour (Theme::accent().withAlpha (hot ? 0.38f : 0.2f));
        g.strokePath (val, juce::PathStrokeType (thick + 8.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    g.setColour (Theme::accent());
    g.strokePath (val, juce::PathStrokeType (thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float bodyR = radius - thick - 4.f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff25402f), c.x - bodyR * 0.4f, c.y - bodyR * 0.5f,
                                             juce::Colour (0xff09110c), c.x + bodyR, c.y + bodyR, true));
    g.fillEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2.f, bodyR * 2.f);
    g.setColour (hot ? Theme::accent().withAlpha (0.8f) : Theme::edge());
    g.drawEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2.f, bodyR * 2.f, 1.4f);

    juce::Path pointer;
    pointer.addRoundedRectangle (-1.8f, -bodyR + 4.f, 3.6f, bodyR * 0.4f, 1.8f);
    g.setColour (hot ? Theme::lime() : juce::Colours::white);
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (c.x, c.y));

    const float ex = c.x + arcR * std::sin (angle), ey = c.y - arcR * std::cos (angle);
    g.setGradientFill (juce::ColourGradient (Theme::lime().withAlpha (0.9f), ex, ey, juce::Colours::transparentBlack, ex + 10.f, ey, true));
    g.fillEllipse (ex - 10.f, ey - 10.f, 20.f, 20.f);
    g.setColour (juce::Colours::white);
    const float dr = 3.2f + 0.8f * std::sin (t * 4.f);
    g.fillEllipse (ex - dr, ey - dr, dr * 2.f, dr * 2.f);
}

void MollyLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool highlighted, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.5f);
    const bool on = b.getToggleState();
    auto base = on ? Theme::accent().darker (0.35f) : juce::Colour (0xff142219);
    if (highlighted) base = base.brighter (0.15f);
    if (down)        base = base.brighter (0.3f);

    g.setGradientFill (juce::ColourGradient (base.brighter (0.12f), 0.f, r.getY(), base.darker (0.25f), 0.f, r.getBottom(), false));
    g.fillRoundedRectangle (r, 8.f);
    if (on)
    {
        g.setColour (Theme::lime().withAlpha (0.25f));
        g.drawRoundedRectangle (r.expanded (2.f), 10.f, 3.f);
    }
    g.setColour (on ? Theme::lime() : Theme::edge());
    g.drawRoundedRectangle (r, 8.f, 1.2f);
}

//==============================================================================
AtmosphereLayer::AtmosphereLayer()
{
    setInterceptsMouseClicks (false, false);
    leaf = makeLeafPath();
    juce::Random rng (42);

    for (int i = 0; i < 22; ++i)
        puffs.push_back ({ rng.nextFloat(), rng.nextFloat() * 1.3f, 0.10f + rng.nextFloat() * 0.16f,
                           0.0005f + rng.nextFloat() * 0.0011f, rng.nextFloat() * 0.0006f,
                           rng.nextFloat() * 6.28f, 0.035f + rng.nextFloat() * 0.06f });

    for (int i = 0; i < 7; ++i)
        leaves.push_back ({ rng.nextFloat(), rng.nextFloat() * 1.2f, 18.f + rng.nextFloat() * 30.f, rng.nextFloat() * 6.28f,
                            (rng.nextFloat() - 0.5f) * 0.012f, 0.0006f + rng.nextFloat() * 0.0012f,
                            (rng.nextFloat() - 0.5f) * 0.0004f, 0.05f + rng.nextFloat() * 0.07f });
    startTimerHz (30);
}

void AtmosphereLayer::timerCallback()
{
    t += 1.f / 30.f;
    for (auto& p : puffs)
    {
        p.y -= p.vy;
        p.x += std::sin (t * 0.5f + p.phase) * p.drift;
        if (p.y < -0.3f) { p.y = 1.25f; p.x = std::fmod (p.x * 7.13f + 0.37f, 1.f); }
    }
    for (auto& l : leaves)
    {
        l.y -= l.vy;
        l.x += l.vx;
        l.rot += l.vr;
        if (l.y < -0.15f) { l.y = 1.15f; l.x = std::fmod (std::fabs (l.x) * 5.7f + 0.21f, 1.f); }
    }
    repaint();
}

void AtmosphereLayer::paint (juce::Graphics& g)
{
    const float w = (float) getWidth(), h = (float) getHeight();

    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff07140c), w * 0.5f, 0.f, juce::Colour (0xff020503), w * 0.5f, h, false));
    g.fillRect (getLocalBounds());
    g.setGradientFill (juce::ColourGradient (Theme::accent().withAlpha (0.16f), w * 0.5f, -h * 0.1f,
                                             juce::Colours::transparentBlack, w * 0.5f, h * 0.55f, true));
    g.fillRect (getLocalBounds());

    const float m = juce::jmin (w, h);
    for (auto& p : puffs)
    {
        const float cx = p.x * w, cy = p.y * h, rad = p.r * m * 1.6f;
        g.setGradientFill (juce::ColourGradient (Theme::accent().withAlpha (p.alpha), cx, cy,
                                                 juce::Colours::transparentBlack, cx + rad, cy, true));
        g.fillEllipse (cx - rad, cy - rad, rad * 2.f, rad * 2.f);
    }
    for (auto& l : leaves)
    {
        g.setColour (Theme::accent().withAlpha (l.alpha));
        g.fillPath (leaf, juce::AffineTransform::rotation (l.rot).scaled (l.s).translated (l.x * w, l.y * h));
    }
}

//==============================================================================
void LeafLogo::timerCallback()
{
    lvl = juce::jmax (lvl * 0.88f, juce::jmax (proc.levelL.load(), proc.levelR.load()));
    t += 1.f / 30.f;
    repaint();
}

void LeafLogo::paint (juce::Graphics& g)
{
    const float w = (float) getWidth(), h = (float) getHeight();
    const float pulse = 1.f + 0.07f * juce::jmin (1.f, lvl * 3.f) + 0.015f * std::sin (t * 2.f);
    const float s = h * 0.60f * pulse;

    juce::Path p = leaf;
    p.applyTransform (juce::AffineTransform::rotation (0.05f * std::sin (t * 1.1f)).scaled (s).translated (w * 0.5f, h * 0.64f));

    for (int i = 3; i >= 1; --i)
    {
        g.setColour (Theme::accent().withAlpha (0.07f + 0.05f * juce::jmin (1.f, lvl * 3.f)));
        g.strokePath (p, juce::PathStrokeType ((float) i * 3.f));
    }
    g.setGradientFill (juce::ColourGradient (Theme::lime(), 0.f, h * 0.1f, Theme::accent().darker (0.2f), 0.f, h * 0.95f, false));
    g.fillPath (p);
}

//==============================================================================
void VisualPanel::timerCallback()
{
    t += 1.f / 30.f;

    if (kind == VisualKind::Tune)
    {
        const float det = proc.visTuneMidi.load(), tgt = proc.visTuneTarget.load();
        if (det > 0.f) needle += 0.3f * (juce::jlimit (-50.f, 50.f, (det - tgt) * 100.f) - needle);
        else           needle *= 0.85f;
    }
    else if (kind == VisualKind::Master)
    {
        dispL = juce::jmax (proc.levelL.load(), dispL * 0.86f);
        dispR = juce::jmax (proc.levelR.load(), dispR * 0.86f);
    }
    else if (kind == VisualKind::Comp)
    {
        grHist[(size_t) grPos] = -proc.visGr.load();
        grPos = (grPos + 1) % 120;
    }
    else if (kind == VisualKind::Riser)
    {
        riserShown += 0.3f * (proc.visRiser.load() - riserShown);
    }

    if (isShowing()) repaint();
}

void VisualPanel::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1.f);
    g.setColour (juce::Colour (0xff050c07).withAlpha (0.9f));
    g.fillRoundedRectangle (r, 12.f);
    g.setColour (Theme::edge());
    g.drawRoundedRectangle (r, 12.f, 1.3f);

    auto inner = r.reduced (12.f);
    switch (kind)
    {
        case VisualKind::Scope:   drawScope (g, inner, -100.f); break;
        case VisualKind::Gate:    drawScope (g, inner, pv (PID::gateThresh)); break;
        case VisualKind::Tune:    drawTune (g, inner); break;
        case VisualKind::Eq:      drawEq (g, inner); break;
        case VisualKind::Comp:    drawComp (g, inner); break;
        case VisualKind::Drive:   drawDrive (g, inner); break;
        case VisualKind::Delay:   drawDelay (g, inner); break;
        case VisualKind::Stutter: drawStutter (g, inner); break;
        case VisualKind::Riser:   drawRiser (g, inner); break;
        case VisualKind::Master:  drawMaster (g, inner); break;
    }
}

void VisualPanel::drawScope (juce::Graphics& g, juce::Rectangle<float> area, float thresholdDb)
{
    const int N = 256;
    const int pos = proc.scopePos.load (std::memory_order_relaxed);
    const float cy = area.getCentreY(), hh = area.getHeight() * 0.5f;

    g.setColour (Theme::edge().withAlpha (0.7f));
    g.drawLine (area.getX(), cy, area.getRight(), cy, 1.f);

    std::array<float, 256> amp {};
    for (int i = 0; i < N; ++i)
    {
        const float v = proc.scope[(size_t) ((pos + i) & 255)].load (std::memory_order_relaxed);
        const float db = juce::Decibels::gainToDecibels (v, -60.f);
        amp[(size_t) i] = juce::jlimit (0.f, 1.f, (db + 60.f) / 60.f) * hh * 0.95f;
    }

    juce::Path shape;
    shape.startNewSubPath (area.getX(), cy - amp[0]);
    for (int i = 1; i < N; ++i)
        shape.lineTo (area.getX() + area.getWidth() * (float) i / (float) (N - 1), cy - amp[(size_t) i]);
    for (int i = N - 1; i >= 0; --i)
        shape.lineTo (area.getX() + area.getWidth() * (float) i / (float) (N - 1), cy + amp[(size_t) i]);
    shape.closeSubPath();

    g.setGradientFill (juce::ColourGradient (Theme::accent().withAlpha (0.55f), 0.f, area.getY(),
                                             Theme::accent().withAlpha (0.12f), 0.f, cy, false));
    g.fillPath (shape);
    g.setColour (Theme::lime().withAlpha (0.85f));
    g.strokePath (shape, juce::PathStrokeType (1.3f));

    if (thresholdDb > -90.f)
    {
        const float off = juce::jlimit (0.f, 1.f, (thresholdDb + 60.f) / 60.f) * hh * 0.95f;
        g.setColour (Theme::lime().withAlpha (0.7f));
        g.drawLine (area.getX(), cy - off, area.getRight(), cy - off, 1.2f);
        g.drawLine (area.getX(), cy + off, area.getRight(), cy + off, 1.2f);
        g.setFont (juce::Font (juce::FontOptions (11.f, juce::Font::bold)));
        g.drawText ("THRESHOLD", area.withHeight (16.f).withY (cy - off - 18.f), juce::Justification::centredRight);
    }
}

void VisualPanel::drawTune (juce::Graphics& g, juce::Rectangle<float> area)
{
    auto noteName = [] (int m)
    {
        static const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        return juce::String (names[((m % 12) + 12) % 12]) + juce::String (m / 12 - 1);
    };

    const float det = proc.visTuneMidi.load(), tgt = proc.visTuneTarget.load();
    const bool on = pv (PID::tuneOn) > 0.5f;
    juce::String big = "--", sub = on ? "listening..." : "tune is off";

    if (det > 0.f)
    {
        const int cents = (int) std::lround ((det - tgt) * 100.f);
        big = noteName ((int) std::lround (tgt));
        sub = "in: " + noteName ((int) std::lround (det)) + "   " + (cents >= 0 ? "+" : "") + juce::String (cents) + " cents";
    }

    auto top = area.removeFromTop (area.getHeight() * 0.62f);
    g.setColour (det > 0.f ? Theme::lime() : juce::Colours::white.withAlpha (0.3f));
    g.setFont (juce::Font (juce::FontOptions (juce::jmin (top.getHeight() * 0.8f, 72.f), juce::Font::bold)));
    g.drawText (big, top, juce::Justification::centred);
    g.setColour (juce::Colours::white.withAlpha (0.55f));
    g.setFont (juce::Font (juce::FontOptions (13.f, juce::Font::bold)));
    g.drawText (sub, area.removeFromTop (20.f), juce::Justification::centred);

    const float y = area.getCentreY() + 4.f, half = area.getWidth() * 0.45f, cx = area.getCentreX();
    g.setColour (Theme::edge());
    g.drawLine (cx - half, y, cx + half, y, 2.f);
    for (int i = -5; i <= 5; ++i)
    {
        const float x = cx + (float) i / 5.f * half;
        g.setColour (i == 0 ? Theme::lime() : Theme::edge().brighter (0.3f));
        g.drawLine (x, y - (i == 0 ? 9.f : 5.f), x, y + (i == 0 ? 9.f : 5.f), i == 0 ? 2.f : 1.f);
    }
    const float nx = cx + needle / 50.f * half;
    g.setGradientFill (juce::ColourGradient (Theme::accent().withAlpha (0.8f), nx, y, juce::Colours::transparentBlack, nx + 16.f, y, true));
    g.fillEllipse (nx - 16.f, y - 16.f, 32.f, 32.f);
    g.setColour (juce::Colours::white);
    g.fillEllipse (nx - 5.f, y - 5.f, 10.f, 10.f);
}

void VisualPanel::drawEq (juce::Graphics& g, juce::Rectangle<float> area)
{
    const double sr = 48000.0;
    mv::Biquad hp, lo, mid, hi;
    hp.highpass (sr, pv (PID::eqHpf), 0.707);
    lo.lowShelf (sr, 120.0, pv (PID::eqLow));
    mid.peaking (sr, pv (PID::eqMidF), 0.9, pv (PID::eqMid));
    hi.highShelf (sr, 9000.0, pv (PID::eqHigh));
    const float alpha = pv (PID::eqOn) > 0.5f ? 1.f : 0.35f;

    auto xOf = [&] (double f) { return area.getX() + area.getWidth() * (float) (std::log10 (f / 20.0) / 3.0); };
    auto yOf = [&] (double db) { return area.getCentreY() - (float) (db / 15.0) * area.getHeight() * 0.5f; };

    g.setFont (juce::Font (juce::FontOptions (10.f, juce::Font::bold)));
    for (double f : { 100.0, 1000.0, 10000.0 })
    {
        g.setColour (Theme::edge());
        g.drawLine (xOf (f), area.getY(), xOf (f), area.getBottom(), 1.f);
        g.setColour (juce::Colours::white.withAlpha (0.35f));
        g.drawText (f >= 1000.0 ? juce::String ((int) (f / 1000.0)) + "k" : juce::String ((int) f),
                    juce::Rectangle<float> (xOf (f) + 3.f, area.getBottom() - 14.f, 36.f, 12.f), juce::Justification::centredLeft);
    }
    for (double db : { -12.0, -6.0, 0.0, 6.0, 12.0 })
    {
        g.setColour (db == 0.0 ? Theme::edge().brighter (0.4f) : Theme::edge());
        g.drawLine (area.getX(), yOf (db), area.getRight(), yOf (db), 1.f);
    }

    juce::Path curve;
    const int N = 160;
    for (int i = 0; i < N; ++i)
    {
        const double f = 20.0 * std::pow (10.0, 3.0 * i / (N - 1));
        const double mag = hp.magnitude (sr, f) * lo.magnitude (sr, f) * mid.magnitude (sr, f) * hi.magnitude (sr, f);
        const double db = juce::jlimit (-15.0, 15.0, 20.0 * std::log10 (mag + 1e-9));
        if (i == 0) curve.startNewSubPath (xOf (f), yOf (db)); else curve.lineTo (xOf (f), yOf (db));
    }
    juce::Path fillP = curve;
    fillP.lineTo (area.getRight(), area.getCentreY());
    fillP.lineTo (area.getX(), area.getCentreY());
    fillP.closeSubPath();
    g.setColour (Theme::accent().withAlpha (0.25f * alpha));
    g.fillPath (fillP);
    g.setColour (Theme::lime().withAlpha (alpha));
    g.strokePath (curve, juce::PathStrokeType (2.f));
}

void VisualPanel::drawComp (juce::Graphics& g, juce::Rectangle<float> area)
{
    g.setColour (juce::Colours::white.withAlpha (0.5f));
    g.setFont (juce::Font (juce::FontOptions (12.f, juce::Font::bold)));
    const float cur = grHist[(size_t) ((grPos + 119) % 120)];
    g.drawText ("GAIN REDUCTION", area.removeFromTop (16.f), juce::Justification::centredLeft);
    g.setColour (Theme::lime());
    g.setFont (juce::Font (juce::FontOptions (30.f, juce::Font::bold)));
    g.drawText ("-" + juce::String (cur, 1) + " dB", area.removeFromTop (38.f), juce::Justification::centredLeft);

    g.setColour (Theme::edge());
    g.drawLine (area.getX(), area.getY(), area.getRight(), area.getY(), 1.f);

    juce::Path p;
    p.startNewSubPath (area.getX(), area.getY());
    for (int i = 0; i < 120; ++i)
    {
        const float v = juce::jlimit (0.f, 1.f, grHist[(size_t) ((grPos + i) % 120)] / 18.f);
        p.lineTo (area.getX() + area.getWidth() * (float) i / 119.f, area.getY() + v * area.getHeight());
    }
    p.lineTo (area.getRight(), area.getY());
    p.closeSubPath();
    g.setGradientFill (juce::ColourGradient (Theme::accent().withAlpha (0.65f), 0.f, area.getY(),
                                             Theme::accent().withAlpha (0.08f), 0.f, area.getBottom(), false));
    g.fillPath (p);
    g.setColour (Theme::lime().withAlpha (0.9f));
    g.strokePath (p, juce::PathStrokeType (1.3f));
}

void VisualPanel::drawDrive (juce::Graphics& g, juce::Rectangle<float> area)
{
    const float gain = std::pow (10.f, pv (PID::driveAmount) / 20.f);
    const float mix = pv (PID::driveMix) * 0.01f, comp = 1.f / std::sqrt (gain);
    const float side = juce::jmin (area.getWidth(), area.getHeight());
    auto box = area.withSizeKeepingCentre (side, side);
    const float alpha = pv (PID::driveOn) > 0.5f ? 1.f : 0.4f;

    g.setColour (Theme::edge());
    g.drawLine (box.getX(), box.getCentreY(), box.getRight(), box.getCentreY(), 1.f);
    g.drawLine (box.getCentreX(), box.getY(), box.getCentreX(), box.getBottom(), 1.f);
    g.setColour (Theme::edge().brighter (0.3f));
    g.drawLine (box.getX(), box.getBottom(), box.getRight(), box.getY(), 1.f);

    auto mapX = [&] (float x) { return box.getCentreX() + x * box.getWidth() * 0.5f; };
    auto mapY = [&] (float y) { return box.getCentreY() - y * box.getHeight() * 0.5f; };
    auto shape = [&] (float x) { const float y = std::tanh (x * gain) * comp; return x + (y - x) * mix; };

    juce::Path c;
    for (int i = 0; i <= 64; ++i)
    {
        const float x = -1.f + 2.f * (float) i / 64.f;
        if (i == 0) c.startNewSubPath (mapX (x), mapY (shape (x))); else c.lineTo (mapX (x), mapY (shape (x)));
    }
    g.setColour (Theme::accent().withAlpha (0.25f * alpha));
    g.strokePath (c, juce::PathStrokeType (9.f));
    g.setColour (Theme::lime().withAlpha (alpha));
    g.strokePath (c, juce::PathStrokeType (2.2f));

    const float dx = std::sin (t * 1.7f);
    g.setColour (juce::Colours::white);
    g.fillEllipse (mapX (dx) - 4.f, mapY (shape (dx)) - 4.f, 8.f, 8.f);
}

void VisualPanel::drawDelay (juce::Graphics& g, juce::Rectangle<float> area)
{
    const float fb = pv (PID::delayFb) * 0.01f, mix = pv (PID::delayMix) * 0.01f;
    const bool on = pv (PID::delayOn) > 0.5f;
    const int n = 7;
    const float gap = 10.f, bw = (area.getWidth() - gap * (float) (n - 1)) / (float) n;
    const float baseY = area.getBottom() - 6.f;

    g.setColour (Theme::edge());
    g.drawLine (area.getX(), baseY, area.getRight(), baseY, 1.f);

    const float sweep = std::fmod (t * 0.7f, 1.f);
    for (int i = 0; i < n; ++i)
    {
        const float lvl = i == 0 ? 1.f : mix * std::pow (fb, (float) (i - 1));
        const float bh = juce::jmax (3.f, lvl * (area.getHeight() - 14.f));
        auto bar = juce::Rectangle<float> (area.getX() + (float) i * (bw + gap), baseY - bh, bw, bh);
        const float centre = (bar.getCentreX() - area.getX()) / area.getWidth();
        const float glow = juce::jmax (0.f, 1.f - std::fabs (centre - sweep) * 5.f);
        g.setColour ((i == 0 ? juce::Colours::white : Theme::accent()).withAlpha ((on ? 0.45f : 0.2f) + 0.5f * glow));
        g.fillRoundedRectangle (bar, 4.f);
        if (glow > 0.f)
        {
            g.setColour (Theme::lime().withAlpha (0.35f * glow));
            g.drawRoundedRectangle (bar.expanded (3.f), 6.f, 2.f);
        }
    }
}

void VisualPanel::drawStutter (juce::Graphics& g, juce::Rectangle<float> area)
{
    static const int counts[6] { 1, 2, 3, 4, 6, 8 };
    static const float pattern[8] { 0.4f, 0.8f, 0.55f, 0.95f, 0.35f, 0.7f, 0.5f, 0.85f };
    const int reps = counts[juce::jlimit (0, 5, (int) pv (PID::stutterRepeats))];
    const int boxes = 1 + reps;
    const bool on = pv (PID::stutterOn) > 0.5f;
    const float phase = on ? proc.visStutter.load() : 0.f;
    const int active = juce::jlimit (0, boxes - 1, (int) (phase * (float) boxes));
    const float gap = 6.f, bw = (area.getWidth() - gap * (float) (boxes - 1)) / (float) boxes;
    auto row = area.withSizeKeepingCentre (area.getWidth(), juce::jmin (area.getHeight(), 120.f));

    for (int i = 0; i < boxes; ++i)
    {
        auto b = juce::Rectangle<float> (row.getX() + (float) i * (bw + gap), row.getY(), bw, row.getHeight());
        const bool cur = on && i == active;
        g.setColour ((i == 0 ? Theme::lime() : Theme::accent()).withAlpha (cur ? 0.4f : 0.12f));
        g.fillRoundedRectangle (b, 6.f);
        g.setColour (i == 0 ? Theme::lime() : Theme::accent().withAlpha (0.7f));
        g.drawRoundedRectangle (b, 6.f, cur ? 2.2f : 1.1f);

        for (int k = 0; k < 8; ++k)
        {
            const float bx = b.getX() + b.getWidth() * (((float) k + 0.5f) / 8.f);
            const float bh = pattern[k] * b.getHeight() * 0.7f;
            g.setColour (juce::Colours::white.withAlpha (cur ? 0.9f : 0.35f));
            g.drawLine (bx, b.getCentreY() - bh * 0.5f, bx, b.getCentreY() + bh * 0.5f, juce::jmax (1.5f, bw / 20.f));
        }
    }
    if (on)
    {
        const float px = row.getX() + row.getWidth() * phase;
        g.setColour (juce::Colours::white);
        g.drawLine (px, row.getY() - 6.f, px, row.getBottom() + 6.f, 2.f);
    }
    g.setColour (juce::Colours::white.withAlpha (0.45f));
    g.setFont (juce::Font (juce::FontOptions (11.f, juce::Font::bold)));
    g.drawText ("LIVE SLICE + " + juce::String (reps) + " REPEATS", area.removeFromBottom (16.f), juce::Justification::centred);
}

void VisualPanel::drawRiser (juce::Graphics& g, juce::Rectangle<float> area)
{
    auto curveY = [] (float x) { return x * x * (0.2f + 0.8f * x); };
    auto box = area.reduced (4.f, 14.f);
    auto mapX = [&] (float x) { return box.getX() + x * box.getWidth(); };
    auto mapY = [&] (float y) { return box.getBottom() - y * box.getHeight(); };

    juce::Path full, done;
    for (int i = 0; i <= 100; ++i)
    {
        const float x = (float) i / 100.f;
        if (i == 0) full.startNewSubPath (mapX (x), mapY (curveY (x))); else full.lineTo (mapX (x), mapY (curveY (x)));
        if (x <= riserShown)
        {
            if (i == 0) done.startNewSubPath (mapX (x), mapY (curveY (x))); else done.lineTo (mapX (x), mapY (curveY (x)));
        }
    }
    g.setColour (Theme::edge());
    g.drawLine (box.getX(), box.getBottom(), box.getRight(), box.getBottom(), 1.f);
    g.strokePath (full, juce::PathStrokeType (2.f));

    if (riserShown > 0.01f)
    {
        juce::Path area2 = done;
        area2.lineTo (mapX (riserShown), box.getBottom());
        area2.lineTo (box.getX(), box.getBottom());
        area2.closeSubPath();
        g.setGradientFill (juce::ColourGradient (Theme::accent().withAlpha (0.5f), 0.f, box.getY(),
                                                 Theme::accent().withAlpha (0.05f), 0.f, box.getBottom(), false));
        g.fillPath (area2);
        g.setColour (Theme::accent().withAlpha (0.3f));
        g.strokePath (done, juce::PathStrokeType (9.f));
        g.setColour (Theme::lime());
        g.strokePath (done, juce::PathStrokeType (2.5f));
        const float px = mapX (riserShown), py = mapY (curveY (riserShown));
        g.setColour (juce::Colours::white);
        g.fillEllipse (px - 5.f, py - 5.f, 10.f, 10.f);
    }
    g.setColour (juce::Colours::white.withAlpha (0.5f));
    g.setFont (juce::Font (juce::FontOptions (11.f, juce::Font::bold)));
    g.drawText (riserShown > 0.01f ? "BUILDING..." : "HOLD THE BUTTON TO BUILD", area.removeFromTop (14.f), juce::Justification::centred);
}

void VisualPanel::drawMaster (juce::Graphics& g, juce::Rectangle<float> area)
{
    auto meters = area.removeFromLeft (area.getWidth() * 0.28f);
    area.removeFromLeft (12.f);
    drawScope (g, area, -100.f);

    const float bw = (meters.getWidth() - 8.f) * 0.5f;
    auto drawBar = [&] (juce::Rectangle<float> r, float level)
    {
        g.setColour (juce::Colour (0xff0c1a11));
        g.fillRoundedRectangle (r, 4.f);
        const float db = juce::Decibels::gainToDecibels (level, -60.f);
        const float pos = juce::jmap (juce::jlimit (-60.f, 0.f, db), -60.f, 0.f, 0.f, 1.f);
        auto fill = r.withTrimmedTop (r.getHeight() * (1.f - pos));
        g.setColour (db > -1.f ? juce::Colours::red : db > -9.f ? juce::Colour (0xffe0d035) : Theme::accent());
        g.fillRoundedRectangle (fill, 4.f);
    };
    drawBar (meters.removeFromLeft (bw), dispL);
    meters.removeFromLeft (8.f);
    drawBar (meters, dispR);
}

//==============================================================================
void PowerSwitch::timerCallback()
{
    pos += 0.3f * ((getToggleState() ? 1.f : 0.f) - pos);
    if (isShowing()) repaint();
}

void PowerSwitch::paintButton (juce::Graphics& g, bool highlighted, bool)
{
    auto r = getLocalBounds().toFloat();
    const float pillW = 56.f, pillH = 28.f;
    auto pill = juce::Rectangle<float> (r.getRight() - pillW, r.getCentreY() - pillH * 0.5f, pillW, pillH);
    const bool on = getToggleState();
    const float t = (float) juce::Time::getMillisecondCounterHiRes() * 0.001f;

    if (on)
    {
        g.setColour (Theme::accent().withAlpha (0.18f + 0.07f * std::sin (t * 3.f)));
        g.fillRoundedRectangle (pill.expanded (4.f), pillH * 0.5f + 4.f);
    }
    g.setColour (juce::Colour (0xff17251c).interpolatedWith (Theme::accent().darker (0.2f), pos));
    g.fillRoundedRectangle (pill, pillH * 0.5f);
    g.setColour (on ? Theme::lime() : Theme::edge());
    g.drawRoundedRectangle (pill, pillH * 0.5f, 1.4f);

    const float kx = pill.getX() + 14.f + pos * (pillW - 28.f);
    g.setColour (juce::Colours::white.interpolatedWith (Theme::lime(), pos));
    g.fillEllipse (kx - 10.f, pill.getCentreY() - 10.f, 20.f, 20.f);

    g.setColour (juce::Colours::white.withAlpha (on ? 0.95f : (highlighted ? 0.8f : 0.55f)));
    g.setFont (juce::Font (juce::FontOptions (13.f, juce::Font::bold)));
    g.drawText (getButtonText().toUpperCase(), r.withTrimmedRight (pillW + 12.f), juce::Justification::centredRight);
}

//==============================================================================
int TabBar::indexAt (int x) const
{
    const int n = (int) tabs.size();
    if (n == 0) return 0;
    return juce::jlimit (0, n - 1, (int) ((float) x / ((float) getWidth() / (float) n)));
}

void TabBar::mouseDown (const juce::MouseEvent& e)
{
    selected = indexAt (e.x);
    if (onSelect) onSelect (selected);
}

void TabBar::mouseMove (const juce::MouseEvent& e) { hover = indexAt (e.x); }

void TabBar::timerCallback()
{
    const int n = (int) tabs.size();
    if (n == 0) return;
    const float tw = (float) getWidth() / (float) n;
    const float tx = (float) selected * tw + 10.f, tuw = tw - 20.f;
    if (snap) { ux = tx; uw = tuw; snap = false; }
    else      { ux += 0.28f * (tx - ux); uw += 0.28f * (tuw - uw); }
    if (isShowing()) repaint();
}

void TabBar::paint (juce::Graphics& g)
{
    const int n = (int) tabs.size();
    if (n == 0) return;
    const float w = (float) getWidth(), h = (float) getHeight(), tw = w / (float) n;
    const float t = (float) juce::Time::getMillisecondCounterHiRes() * 0.001f;

    g.setColour (Theme::edge());
    g.drawLine (0.f, h - 1.f, w, h - 1.f, 1.f);

    for (int i = 0; i < n; ++i)
    {
        auto r = juce::Rectangle<float> ((float) i * tw, 0.f, tw, h);
        const bool sel = i == selected;
        const bool on = tabs[(size_t) i].onId.isNotEmpty()
                        && proc.apvts.getRawParameterValue (tabs[(size_t) i].onId)->load() > 0.5f;

        if (i == hover && ! sel)
        {
            g.setColour (Theme::accent().withAlpha (0.08f));
            g.fillRoundedRectangle (r.reduced (3.f, 4.f), 8.f);
        }

        const float cx = r.getCentreX();
        if (on)
        {
            g.setColour (Theme::accent().withAlpha (0.25f + 0.1f * std::sin (t * 3.f + (float) i)));
            g.fillEllipse (cx - 7.f, 6.f, 14.f, 14.f);
        }
        g.setColour (on ? Theme::lime() : juce::Colour (0xff2b3d32));
        g.fillEllipse (cx - 3.f, 10.f, 6.f, 6.f);

        g.setColour (juce::Colours::white.withAlpha (sel ? 1.f : (i == hover ? 0.85f : 0.55f)));
        g.setFont (juce::Font (juce::FontOptions (12.f, juce::Font::bold)));
        g.drawText (tabs[(size_t) i].name.toUpperCase(), r.withTrimmedTop (18.f), juce::Justification::centred);
    }

    g.setColour (Theme::accent().withAlpha (0.28f));
    g.fillRoundedRectangle (ux - 3.f, h - 7.f, uw + 6.f, 7.f, 3.5f);
    g.setColour (Theme::lime());
    g.fillRoundedRectangle (ux, h - 4.f, uw, 3.f, 1.5f);
}

//==============================================================================
ModulePage::ModulePage (MollyVoxProcessor& p, const ModuleSpec& spec)
    : proc (p), title (spec.title), description (spec.description), onId (spec.onId), holdId (spec.holdId),
      hasPower (spec.onId.isNotEmpty()), visual (spec.visual, p)
{
    auto& apvts = p.apvts;

    if (hasPower)
    {
        power.setButtonText (spec.powerText.isNotEmpty() ? spec.powerText : juce::String ("Active"));
        addAndMakeVisible (power);
        powerAtt = std::make_unique<ButtonAtt> (apvts, spec.onId, power);
    }

    for (auto& c : spec.ctrls)
    {
        auto ctl = std::make_unique<Ctl>();
        ctl->label.setText (c.label, juce::dontSendNotification);
        ctl->label.setJustificationType (juce::Justification::centred);
        ctl->label.setFont (juce::Font (juce::FontOptions (12.f, juce::Font::bold)));
        addAndMakeVisible (ctl->label);

        if (c.combo)
        {
            ctl->combo = std::make_unique<juce::ComboBox>();
            ctl->combo->addItemList (apvts.getParameter (c.id)->getAllValueStrings(), 1);
            addAndMakeVisible (*ctl->combo);
            ctl->cAtt = std::make_unique<ComboAtt> (apvts, c.id, *ctl->combo);
        }
        else
        {
            ctl->slider = std::make_unique<juce::Slider>();
            ctl->slider->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            ctl->slider->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 84, 20);
            ctl->slider->setRotaryParameters (juce::MathConstants<float>::pi * 1.2f,
                                              juce::MathConstants<float>::pi * 2.8f, true);
            addAndMakeVisible (*ctl->slider);
            ctl->sAtt = std::make_unique<SliderAtt> (apvts, c.id, *ctl->slider);
        }
        ctls.push_back (std::move (ctl));
    }

    if (spec.holdId.isNotEmpty())
    {
        holdBtn = std::make_unique<juce::TextButton> (spec.holdText);
        addAndMakeVisible (*holdBtn);
        holdBtn->onStateChange = [this]
        {
            const bool down = holdBtn->isDown();
            if (down == held) return;
            held = down;
            if (auto* trig = proc.apvts.getParameter (holdId))
            {
                if (down)
                {
                    if (auto* on = proc.apvts.getParameter (onId))
                    {
                        on->beginChangeGesture();
                        on->setValueNotifyingHost (1.f);
                        on->endChangeGesture();
                    }
                    trig->beginChangeGesture();
                    trig->setValueNotifyingHost (1.f);
                }
                else
                {
                    trig->setValueNotifyingHost (0.f);
                    trig->endChangeGesture();
                }
            }
        };
    }

    addAndMakeVisible (visual);
    updateDim();
    startTimerHz (30);
}

void ModulePage::updateDim()
{
    const float a = (! hasPower || power.getToggleState()) ? 1.f : 0.5f;
    if (a == lastDim) return;
    lastDim = a;
    for (auto& c : ctls)
    {
        c->label.setAlpha (a);
        if (c->slider) c->slider->setAlpha (a);
        if (c->combo)  c->combo->setAlpha (a);
    }
}

void ModulePage::timerCallback()
{
    if (! isShowing()) return;
    updateDim();
    if (holdBtn != nullptr)
        holdBtn->setToggleState (proc.apvts.getRawParameterValue (holdId)->load() > 0.5f, juce::dontSendNotification);
    repaint();
}

void ModulePage::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced (2.f);
    g.setColour (Theme::panel().withAlpha (0.84f));
    g.fillRoundedRectangle (b, 16.f);
    g.setColour (Theme::accent().withAlpha (0.28f));
    g.drawRoundedRectangle (b, 16.f, 1.3f);

    g.setGradientFill (juce::ColourGradient (Theme::lime(), 0.f, 14.f, Theme::accent(), 0.f, 46.f, false));
    g.setFont (juce::Font (juce::FontOptions (30.f, juce::Font::bold)));
    g.drawText (title.toUpperCase(), 24, 12, 420, 36, juce::Justification::centredLeft);

    g.setColour (juce::Colours::white.withAlpha (0.5f));
    g.setFont (juce::Font (juce::FontOptions (13.f)));
    g.drawText (description, 26, 46, juce::jmax (100, getWidth() - 320), 20, juce::Justification::centredLeft);
}

void ModulePage::resized()
{
    auto area = getLocalBounds().reduced (22, 16);
    auto head = area.removeFromTop (56);
    if (hasPower) power.setBounds (head.removeFromRight (230).withSizeKeepingCentre (230, 34));
    area.removeFromTop (8);

    visual.setBounds (area.removeFromRight (juce::roundToInt ((float) area.getWidth() * 0.40f)));
    area.removeFromRight (16);

    if (holdBtn != nullptr)
        holdBtn->setBounds (area.removeFromBottom (58).reduced (0, 6));

    const int n = (int) ctls.size();
    if (n == 0) return;
    const int cw = area.getWidth() / n;
    for (int i = 0; i < n; ++i)
    {
        auto cell = juce::Rectangle<int> (area.getX() + i * cw, area.getY(), cw, area.getHeight()).reduced (2, 0);
        auto& c = *ctls[(size_t) i];
        c.label.setBounds (cell.removeFromTop (20));
        if (c.slider) c.slider->setBounds (cell.withSizeKeepingCentre (cell.getWidth(), juce::jmin (cell.getHeight(), cell.getWidth() + 24)));
        if (c.combo)  c.combo->setBounds (cell.withSizeKeepingCentre (juce::jmax (50, cw - 14), 30));
    }
}

//==============================================================================
static ModuleSpec mk (const juce::String& title, const juce::String& onId, VisualKind vk,
                      const juce::String& desc, std::vector<CtrlSpec> ctrls)
{
    ModuleSpec s;
    s.title = title; s.onId = onId; s.visual = vk; s.description = desc; s.ctrls = std::move (ctrls);
    return s;
}

static std::vector<ModuleSpec> makeSpecs()
{
    std::vector<ModuleSpec> v;
    v.push_back (mk ("Tune", PID::tuneOn, VisualKind::Tune, "Real-time pitch correction. Pick a key and scale. Speed 0 = hard tune.",
                     { { PID::tuneKey, "KEY", true }, { PID::tuneScale, "SCALE", true },
                       { PID::tuneSpeed, "SPEED", false }, { PID::tuneAmount, "AMOUNT", false } }));
    v.push_back (mk ("Gate", PID::gateOn, VisualKind::Gate, "Silences the noise between phrases.",
                     { { PID::gateThresh, "THRESHOLD", false }, { PID::gateRelease, "RELEASE", false } }));
    v.push_back (mk ("EQ", PID::eqOn, VisualKind::Eq, "Low cut, low shelf, mid bell and an air shelf.",
                     { { PID::eqHpf, "LOW CUT", false }, { PID::eqLow, "LOW", false }, { PID::eqMid, "MID", false },
                       { PID::eqMidF, "MID FREQ", false }, { PID::eqHigh, "AIR", false } }));
    v.push_back (mk ("Comp", PID::compOn, VisualKind::Comp, "Evens out the vocal level.",
                     { { PID::compThresh, "THRESHOLD", false }, { PID::compRatio, "RATIO", false }, { PID::compAttack, "ATTACK", false },
                       { PID::compRelease, "RELEASE", false }, { PID::compMakeup, "GAIN", false } }));
    v.push_back (mk ("De-ess", PID::deessOn, VisualKind::Scope, "Tames harsh S and T sounds.",
                     { { PID::deessFreq, "FREQUENCY", false }, { PID::deessAmount, "AMOUNT", false } }));
    v.push_back (mk ("Drive", PID::driveOn, VisualKind::Drive, "Warm saturation with anti-aliasing.",
                     { { PID::driveAmount, "DRIVE", false }, { PID::driveMix, "MIX", false } }));
    v.push_back (mk ("Double", PID::doubleOn, VisualKind::Scope, "Thickens the vocal with two modulated copies.",
                     { { PID::doubleAmount, "AMOUNT", false }, { PID::doubleTime, "TIME", false } }));
    v.push_back (mk ("Chorus", PID::chorusOn, VisualKind::Scope, "Lush stereo movement.",
                     { { PID::chorusRate, "RATE", false }, { PID::chorusDepth, "DEPTH", false }, { PID::chorusMix, "MIX", false } }));
    v.push_back (mk ("Stutter", PID::stutterOn, VisualKind::Stutter, "Beat repeat: grabs a slice of the vocal and repeats it, in time.",
                     { { PID::stutterRate, "SLICE", true }, { PID::stutterRepeats, "REPEATS", true },
                       { PID::stutterGate, "GATE", false }, { PID::stutterMix, "MIX", false } }));
    v.push_back (mk ("Delay", PID::delayOn, VisualKind::Delay, "Ping-pong echoes locked to the host tempo.",
                     { { PID::delayDiv, "TIME", true }, { PID::delayFb, "FEEDBACK", false }, { PID::delayMix, "MIX", false } }));
    v.push_back (mk ("Verb", PID::verbOn, VisualKind::Scope, "Smooth room-to-hall reverb.",
                     { { PID::verbSize, "SIZE", false }, { PID::verbDamp, "DAMP", false }, { PID::verbMix, "MIX", false } }));

    auto riser = mk ("Riser", PID::riserOn, VisualKind::Riser, "Hold the button to build a noise / siren sweep. Length follows the host tempo.",
                     { { PID::riserType, "TYPE", true }, { PID::riserLen, "LENGTH", true },
                       { PID::riserLevel, "LEVEL", false }, { PID::riserTone, "TONE", false } });
    riser.holdId = PID::riserTrig;
    riser.holdText = "HOLD TO RISE";
    v.push_back (riser);

    auto master = mk ("Master", PID::limitOn, VisualKind::Master, "Input, output and a safety limiter.",
                      { { PID::inGain, "INPUT", false }, { PID::outGain, "OUTPUT", false }, { PID::limitCeil, "CEILING", false } });
    master.powerText = "Limiter";
    v.push_back (master);
    return v;
}

//==============================================================================
MollyVoxEditor::MollyVoxEditor (MollyVoxProcessor& p)
    : AudioProcessorEditor (&p), processor (p), logo (p), headerScope (VisualKind::Scope, p)
{
    setLookAndFeel (&laf);

    addAndMakeVisible (atmosphere);
    addAndMakeVisible (logo);
    addAndMakeVisible (headerScope);

    std::vector<TabInfo> infos;
    for (auto& spec : makeSpecs())
    {
        infos.push_back ({ spec.title, spec.onId });
        pages.push_back (std::make_unique<ModulePage> (processor, spec));
        addChildComponent (*pages.back());
    }

    tabBar = std::make_unique<TabBar> (processor, infos);
    tabBar->onSelect = [this] (int i) { selectPage (i); };
    addAndMakeVisible (*tabBar);

    for (int i = 0; i < MollyVoxProcessor::getNumFactoryPresets(); ++i)
        presetBox.addItem (MollyVoxProcessor::getFactoryPresetName (i), i + 1);
    presetBox.setTextWhenNothingSelected ("Presets");
    presetBox.onChange = [this] { processor.applyFactoryPreset (presetBox.getSelectedId() - 1); };
    addAndMakeVisible (presetBox);

    for (auto* b : { &prevButton, &nextButton, &saveButton, &loadButton })
        addAndMakeVisible (*b);
    prevButton.onClick = [this] { stepPreset (-1); };
    nextButton.onClick = [this] { stepPreset (1); };
    saveButton.onClick = [this] { savePreset(); };
    loadButton.onClick = [this] { loadPreset(); };

    setResizable (true, true);
    setResizeLimits (900, 620, 1600, 1100);
    setSize (1040, 720);
    selectPage (0);
}

MollyVoxEditor::~MollyVoxEditor() { setLookAndFeel (nullptr); }

void MollyVoxEditor::selectPage (int index)
{
    if (pages.empty()) return;
    index = juce::jlimit (0, (int) pages.size() - 1, index);
    for (size_t i = 0; i < pages.size(); ++i)
        if ((int) i != index) pages[i]->setVisible (false);

    current = index;
    auto& pg = *pages[(size_t) index];
    pg.setAlpha (0.f);
    pg.setBounds (pageBounds.translated (0, 18));
    pg.setVisible (true);
    transition = 0.f;
    if (tabBar != nullptr) tabBar->setSelected (index);
    startTimerHz (60);
}

void MollyVoxEditor::timerCallback()
{
    transition = juce::jmin (1.f, transition + 0.1f);
    const float e = 1.f - std::pow (1.f - transition, 3.f);
    auto& pg = *pages[(size_t) current];
    pg.setAlpha (e);
    pg.setBounds (pageBounds.translated (0, juce::roundToInt ((1.f - e) * 18.f)));
    if (transition >= 1.f)
    {
        pg.setAlpha (1.f);
        pg.setBounds (pageBounds);
        stopTimer();
    }
}

void MollyVoxEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff030804));

    auto t = titleArea.toFloat();
    g.setGradientFill (juce::ColourGradient (Theme::lime(), t.getX(), t.getY(), Theme::accent(), t.getX(), t.getBottom(), false));
    g.setFont (juce::Font (juce::FontOptions (36.f, juce::Font::bold)));
    g.drawText ("MOLLY", t.removeFromTop (t.getHeight() * 0.68f), juce::Justification::centredLeft);
    g.setColour (juce::Colours::white.withAlpha (0.45f));
    g.setFont (juce::Font (juce::FontOptions (12.f, juce::Font::bold)));
    g.drawText ("VOCAL CHAIN", t, juce::Justification::topLeft);
}

void MollyVoxEditor::resized()
{
    auto full = getLocalBounds();
    atmosphere.setBounds (full);

    auto content = full.reduced (16, 12);
    auto header = content.removeFromTop (68);
    logo.setBounds (header.removeFromLeft (62));
    header.removeFromLeft (6);
    titleArea = header.removeFromLeft (200);

    auto presetArea = header.removeFromRight (400).reduced (0, 16);
    prevButton.setBounds (presetArea.removeFromLeft (30));
    presetArea.removeFromLeft (4);
    loadButton.setBounds (presetArea.removeFromRight (58));
    presetArea.removeFromRight (4);
    saveButton.setBounds (presetArea.removeFromRight (58));
    presetArea.removeFromRight (4);
    nextButton.setBounds (presetArea.removeFromRight (30));
    presetArea.removeFromRight (4);
    presetBox.setBounds (presetArea);

    headerScope.setBounds (header.reduced (10, 4));

    content.removeFromTop (6);
    if (tabBar != nullptr) tabBar->setBounds (content.removeFromTop (44));
    content.removeFromTop (8);
    pageBounds = content;

    for (auto& pg : pages)
        if (pg->isVisible() && pg.get() == pages[(size_t) current].get() && transition < 1.f)
            pg->setBounds (pageBounds.translated (0, juce::roundToInt ((1.f - transition) * 18.f)));
        else
            pg->setBounds (pageBounds);
}

void MollyVoxEditor::stepPreset (int delta)
{
    const int n = MollyVoxProcessor::getNumFactoryPresets();
    const int id = presetBox.getSelectedId();
    const int idx = id > 0 ? (((id - 1 + delta) % n) + n) % n : (delta > 0 ? 0 : n - 1);
    presetBox.setSelectedId (idx + 1, juce::sendNotification);
}

void MollyVoxEditor::savePreset()
{
    auto dir = MollyVoxProcessor::getPresetDirectory();
    dir.createDirectory();

    chooser = std::make_unique<juce::FileChooser> ("Save Molly preset", dir.getChildFile ("Untitled.mollypreset"),
                                                   "*.mollypreset", true, false, this);
    chooser->launchAsync (juce::FileBrowserComponent::saveMode
                          | juce::FileBrowserComponent::canSelectFiles
                          | juce::FileBrowserComponent::warnAboutOverwriting,
        [safe = juce::Component::SafePointer<MollyVoxEditor> (this)] (const juce::FileChooser& fc)
        {
            auto f = fc.getResult();
            if (safe == nullptr || f == juce::File())
                return;
            if (! safe->processor.savePresetToFile (f.withFileExtension ("mollypreset")))
                juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
                                                        "Save failed", "Could not write the preset file.");
        });
}

void MollyVoxEditor::loadPreset()
{
    auto dir = MollyVoxProcessor::getPresetDirectory();
    dir.createDirectory();

    chooser = std::make_unique<juce::FileChooser> ("Load Molly preset", dir, "*.mollypreset", true, false, this);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [safe = juce::Component::SafePointer<MollyVoxEditor> (this)] (const juce::FileChooser& fc)
        {
            auto f = fc.getResult();
            if (safe == nullptr || f == juce::File())
                return;
            if (! safe->processor.loadPresetFromFile (f))
                juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
                                                        "Load failed", "That is not a valid Molly preset.");
        });
}
