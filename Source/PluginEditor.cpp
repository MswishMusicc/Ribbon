#include "PluginEditor.h"
#include "Gold.h"
using namespace juce;
using APVTS = AudioProcessorValueTreeState;
static constexpr int W = 1280, H = 934;
static constexpr float micX = 640, micTop = 188;

struct RibbonsEditor::Look : LookAndFeel_V4
{
    Look()
    {
        setColour (PopupMenu::backgroundColourId, Colour (0xff060504)); setColour (TextEditor::backgroundColourId, Colours::black); setColour (TextEditor::textColourId, gold::hot);
        setColour (TextEditor::highlightColourId, gold::dark); setColour (TextEditor::highlightedTextColourId, gold::hot); setColour (TextEditor::outlineColourId, gold::mid); setColour (TextEditor::focusedOutlineColourId, gold::bright); setColour (CaretComponent::caretColourId, gold::bright);
        setColour (Label::textColourId, gold::bright); setColour (Slider::textBoxTextColourId, gold::bright); setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack); setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack); setColour (Slider::textBoxHighlightColourId, gold::dark);
        setColour (TooltipWindow::backgroundColourId, Colour (0xff080603)); setColour (TooltipWindow::textColourId, gold::bright); setColour (TooltipWindow::outlineColourId, gold::mid);
    }
    Label* createSliderTextBox (Slider& s) override { auto* l = LookAndFeel_V4::createSliderTextBox (s); l->setFont (gold::digits (15)); l->setJustificationType (Justification::centred); return l; }
    void drawCornerResizer (Graphics& g, int w, int h, bool over, bool) override
    { g.setColour (over ? gold::hot : gold::rich); for (float k : { .3f, .55f, .8f }) g.drawLine (w * (1 - k), h - 2.0f, w - 2.0f, h * (1 - k), 1.4f); }
    Font getPopupMenuFont() override { return gold::label (17); }
    void drawPopupMenuBackground (Graphics& g, int w, int h) override { g.fillAll (Colours::black); g.setGradientFill (gold::sweep ({ 0, 0, (float) w, (float) h })); g.drawRect (0, 0, w, h, 2); }
    int getPopupMenuBorderSize() override { return 5; }
    void drawPopupMenuItem (Graphics& g, const Rectangle<int>& a, bool sep, bool act, bool hi, bool tick, bool, const String& t, const String&, const Drawable*, const Colour*) override
    {
        if (sep) return; auto r = a.toFloat().reduced (3, 1);
        if (hi && act) { g.setGradientFill (gold::keyGold (r)); g.fillRoundedRectangle (r, 4); }
        g.setColour (hi ? Colours::black : tick ? gold::hot : gold::rich); g.setFont (getPopupMenuFont()); g.drawText (t, r.withTrimmedLeft (26), Justification::centredLeft);
        if (tick) { Path p; p.addStar ({ r.getX() + 13, r.getCentreY() }, 4, 2.2f, 7); g.fillPath (p); }
    }
    void getIdealPopupMenuItemSize (const String& t, bool, int, int& w, int& h) override { h = 32; w = GlyphArrangement::getStringWidthInt (getPopupMenuFont(), t) + 58; }
};

//==============================================================================
struct Knob final : Slider
{
    Knob (APVTS& s, const String& paramId, const String& caption, const String& tip) : name (caption)
    {
        setSliderStyle (RotaryHorizontalVerticalDrag); setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true); setMouseDragSensitivity (240); setVelocityModeParameters (.6, 1, .06, true, ModifierKeys::shiftModifier);
        setTooltip (tip); setTitle (caption); setWantsKeyboardFocus (true); attach (s, paramId);
    }
    void attach (APVTS& s, const String& id)
    { a.reset(); textFromValueFunction = nullptr; valueFromTextFunction = nullptr; a = std::make_unique<APVTS::SliderAttachment> (s, id, *this); if (auto* p = s.getParameter (id)) setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue())); updateText(); repaint(); }
    void resized() override { setTextBoxStyle (TextBoxBelow, false, jmin (getWidth(), 92), 21); Slider::resized(); }
    void mouseEnter (const MouseEvent& e) override { Slider::mouseEnter (e); repaint(); }
    void mouseExit (const MouseEvent& e) override { Slider::mouseExit (e); repaint(); }
    void paint (Graphics& g) override
    {
        const float w = (float) getWidth(), size = jmin (w, (float) getHeight() - 45), cx = w * .5f, cy = size * .5f, R = size * .355f, t = (float) valueToProportionOfLength (getValue());
        const float a0 = -MathConstants<float>::pi * .75f, a1 = -a0, ang = a0 + t * (a1 - a0), ar = size * .435f, lw = jmax (3.0f, size * .026f); const bool lit = isMouseOverOrDragging() || hasKeyboardFocus (false);
        // LED halo: ticks, black channel, glowing gold value
        for (int i = 0; i <= 10; ++i) { const float a = a0 + (a1 - a0) * (float) i / 10; const bool on = (float) i / 10 <= t + .001f; const float r1 = size * .468f, r2 = size * (i % 5 == 0 ? .5f : .49f);
            g.setColour (on ? gold::bright : gold::dark.withAlpha (.8f)); g.drawLine (cx + std::sin (a) * r1, cy - std::cos (a) * r1, cx + std::sin (a) * r2, cy - std::cos (a) * r2, i % 5 == 0 ? 2.0f : 1.4f); }
        Path track, val; track.addCentredArc (cx, cy, ar, ar, 0, a0, a1, true); const PathStrokeType st (lw, PathStrokeType::curved, PathStrokeType::rounded);
        g.setColour (gold::dark.withAlpha (.55f)); g.strokePath (track, PathStrokeType (lw + 1.8f, PathStrokeType::curved, PathStrokeType::rounded)); g.setColour (Colour (0xff070503)); g.strokePath (track, st);
        const bool bi = getMinimum() < 0 || name == "PROXIMITY"; const float z = ! bi ? a0 : name == "PROXIMITY" ? 0.0f : a0 + (a1 - a0) * (float) valueToProportionOfLength (0.0);
        if (std::abs (ang - z) > .01f) { val.addCentredArc (cx, cy, ar, ar, 0, jmin (z, ang), jmax (z, ang), true); for (float k : { 4.2f, 3.0f, 2.0f }) { g.setColour (gold::rich.withAlpha (lit ? .13f : .08f)); g.strokePath (val, PathStrokeType (lw * k, PathStrokeType::curved, PathStrokeType::rounded)); } g.setColour (gold::bright); g.strokePath (val, st); g.setColour (gold::hot); g.strokePath (val, PathStrokeType (lw * .4f, PathStrokeType::curved, PathStrokeType::rounded)); }
        // soft contact shadow and a faint gold reflection in the black gloss
        g.setGradientFill (ColourGradient (Colours::black, cx, cy + R * .16f, Colours::black.withAlpha (0.0f), cx, cy + R * 1.28f, true)); g.fillEllipse (cx - R * 1.2f, cy - R * 1.04f, R * 2.4f, R * 2.4f);
        const float sc = g.getInternalContext().getPhysicalPixelScaleFactor(); const int px = jmax (8, roundToInt (R * 2 * sc));
        if (! img.isValid() || img.getWidth() != px || std::abs (ang - drawn) > .0005f || lit != wasLit) { img = gold::knob (px, ang, lit); drawn = ang; wasLit = lit; }
        g.setImageResamplingQuality (Graphics::highResamplingQuality); g.drawImage (img, { cx - R, cy - R, R * 2, R * 2 });
        gold::sparkle (g, cx - R * .52f, cy - R * .52f, R * (lit ? .22f : .16f));
        const float fs = jlimit (13.0f, 25.0f, size * .125f); gold::engrave (g, gold::textPath (name, gold::label (fs), cx, (float) getHeight() - 28), .8f);
    }
    String name; Image img; float drawn = -99; bool wasLit = false; std::unique_ptr<APVTS::SliderAttachment> a;
};

/** Black glass key that turns to solid polished gold when it is on. */
struct Key : Button
{
    Key (const String& t, const String& tip, int icon_ = 0) : Button (t), icon (icon_) { setTooltip (tip); setTitle (t); }
    void paintButton (Graphics& g, bool over, bool down) override
    {
        auto r = getLocalBounds().toFloat().reduced (3); const bool on = getToggleState(); const float c = jmin (9.0f, r.getHeight() * .3f);
        if (on) { for (float e : { 3.0f, 2.0f, 1.0f }) { g.setColour (gold::rich.withAlpha (.12f)); g.fillRoundedRectangle (r.expanded (e), c + e); } g.setGradientFill (gold::keyGold (r)); g.fillRoundedRectangle (r, c); g.setColour (gold::hot.withAlpha (.9f)); g.drawRoundedRectangle (r.reduced (.6f), c, 1); }
        else { g.setGradientFill (ColourGradient (Colour (over ? 0xff2a2112 : 0xff191510), 0, r.getY(), Colours::black, 0, r.getCentreY(), false)); g.fillRoundedRectangle (r, c); g.setGradientFill (gold::sweep (r)); g.drawRoundedRectangle (r, c, 1.4f); }
        if (down) { g.setColour (Colours::black.withAlpha (.2f)); g.fillRoundedRectangle (r, c); }
        const auto col = on ? Colour (0xff120a00) : over ? gold::hot : gold::rich; float cx = r.getCentreX(); const Font f = gold::label (jmin (r.getHeight() * .46f, fontMax));
        if (icon) { const float iw = 20, tw = GlyphArrangement::getStringWidth (f, getButtonText()), x = cx - (tw + iw + 7) * .5f + iw * .5f, y = r.getCentreY(); Path p;
            if (icon == 1) { p.addEllipse (x - 5, y - 9.5f, 10, 9.5f); p.addEllipse (x - 5, y, 10, 9.5f); }
            else for (int i = 0; i <= 48; ++i) { const float a = MathConstants<float>::twoPi * (float) i / 48, q = 8.5f * (1 + std::cos (a)); const Point<float> pt (x + q * std::sin (a) * .72f, y + 7 - q * std::cos (a)); i ? p.lineTo (pt) : p.startNewSubPath (pt); }
            g.setColour (col); g.strokePath (p, PathStrokeType (1.7f)); cx += (iw + 7) * .5f; g.setFont (f); g.drawText (getButtonText(), Rectangle<float> (tw + 8, r.getHeight()).withCentre ({ cx, r.getCentreY() }), Justification::centred, false); return; }
        g.setColour (col); g.setFont (f); g.drawFittedText (getButtonText(), r.toNearestInt().reduced (4, 0), Justification::centred, 1, .7f);
    }
    int icon; float fontMax = 17;
};
struct SwitchKey final : Key { SwitchKey (APVTS& s, const String& id, const String& t, const String& tip) : Key (t, tip), a (s, id, *this) { setClickingTogglesState (true); } APVTS::ButtonAttachment a; };

/** Round power jewel for the FX modules. */
struct Power final : Button
{
    Power (APVTS& s, const String& id, const String& t) : Button (t), a (s, id, *this) { setClickingTogglesState (true); setTooltip (t + " on / off"); setTitle (t + " on"); }
    void paintButton (Graphics& g, bool over, bool) override
    {
        const bool on = getToggleState(); const auto c = getLocalBounds().toFloat().getCentre(); const float r = 14;
        if (on) { g.setGradientFill (ColourGradient (gold::rich.withAlpha (.55f), c.x, c.y, gold::rich.withAlpha (0.0f), c.x + 22, c.y, true)); g.fillEllipse (c.x - 22, c.y - 22, 44, 44); }
        const Rectangle<float> b (c.x - r, c.y - r, r * 2, r * 2); if (on) g.setGradientFill (gold::keyGold (b)); else g.setColour (Colour (over ? 0xff241c10 : 0xff0c0a07)); g.fillEllipse (b); g.setGradientFill (gold::sweep (b)); g.drawEllipse (b, 1.8f);
        Path p; p.addCentredArc (c.x, c.y + .5f, 6, 6, 0, .7f, MathConstants<float>::twoPi - .7f, true); p.startNewSubPath (c.x, c.y - 7.5f); p.lineTo (c.x, c.y - .5f); g.setColour (on ? Colours::black : gold::rich); g.strokePath (p, PathStrokeType (2.1f, PathStrokeType::curved, PathStrokeType::rounded));
    }
    APVTS::ButtonAttachment a;
};
/** Preset window with arrows and a drop-down list. */
struct Picker final : Component, SettableTooltipClient
{
    Picker (StringArray n, const String& t, bool arr) : names (std::move (n)), arrows (arr) { setTitle (t); setTooltip (t); setMouseCursor (MouseCursor::PointingHandCursor); }
    std::function<int()> get; std::function<void (int)> pick; StringArray names; bool arrows; String placeholder; int hover = 0;
    void choose (int i) { pick (i); repaint(); }
    void step (int d) { const int n = names.size(), c = get(); choose (c < 0 ? 0 : (c + d + n) % n); }
    void open() { PopupMenu m; m.setLookAndFeel (&getLookAndFeel()); for (int i = 0; i < names.size(); ++i) m.addItem (i + 1, names[i], true, i == get());
        m.showMenuAsync (PopupMenu::Options().withTargetComponent (this).withMinimumWidth (getWidth()), [sp = SafePointer<Picker> (this)] (int r) { if (sp && r > 0) sp->choose (r - 1); }); }
    int zone (float x) const { return arrows && x < 34 ? -1 : arrows && x > getWidth() - 34 ? 1 : 0; }
    void mouseDown (const MouseEvent& e) override { const int z = zone (e.position.x); if (z) step (z); else open(); }
    void mouseMove (const MouseEvent& e) override { const int z = zone (e.position.x) + 2; if (z != hover) { hover = z; repaint(); } }
    void mouseExit (const MouseEvent&) override { hover = 0; repaint(); }
    void paint (Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (2); g.setGradientFill (ColourGradient (Colour (0xff1a150d), 0, r.getY(), Colours::black, 0, r.getCentreY(), false)); g.fillRoundedRectangle (r, 9); g.setGradientFill (gold::sweep (r)); g.drawRoundedRectangle (r, 9, 1.6f);
        auto tri = [&] (float x, float dx, float dy, bool h) { Path p; const float y = r.getCentreY(); if (dy > 0) p.addTriangle (x - 6, y - 3, x + 6, y - 3, x, y + 5); else p.addTriangle (x - 4 * dx, y - 7, x - 4 * dx, y + 7, x + 6 * dx, y); g.setGradientFill (gold::mirror (p.getBounds())); g.fillPath (p); if (h) { g.setColour (gold::hot.withAlpha (.6f)); g.fillPath (p); } };
        if (arrows) { tri (19, -1, 0, hover == 1); tri (r.getRight() - 17, 1, 0, hover == 3); } else tri (r.getRight() - 17, 0, 1, hover == 2);
        g.setColour (hover == 2 ? gold::hot : gold::bright); g.setFont (gold::label (arrows ? 18.0f : 15.0f)); const int i = get(); g.drawText (i < 0 ? placeholder : names[i], arrows ? r.reduced (34, 0) : r.withTrimmedLeft (12).withTrimmedRight (30), arrows ? Justification::centred : Justification::centredLeft);
    }
};
struct Meter final : Component
{
    Meter (std::atomic<float>* s) : src (s) { setInterceptsMouseClicks (false, false); }
    std::atomic<float>* src; float v[2] {}, hold[2] {}; int age[2] {}, shown[2] { -1, -1 }, shownHold[2] { -1, -1 }; static constexpr int segs = 30;
    static float pos (float x) { return jlimit (0.0f, 1.0f, (Decibels::gainToDecibels (x, -100.0f) + 48) / 48); }
    void tick()
    {
        bool ch = false;
        for (int c = 0; c < 2; ++c) { const float n = pos (src[c].exchange (0)); v[c] = n > v[c] ? n : jmax (n, v[c] - .022f); if (n >= hold[c]) { hold[c] = n; age[c] = 0; } else if (++age[c] > 35) hold[c] = jmax (v[c], hold[c] - .02f);
            const int s = roundToInt (v[c] * segs), h = roundToInt (hold[c] * segs); if (s != shown[c] || h != shownHold[c]) { shown[c] = s; shownHold[c] = h; ch = true; } }
        if (ch) repaint();
    }
    void paint (Graphics& g) override
    {
        const float w = getWidth() * .5f, sh = (float) getHeight() / segs;
        for (int c = 0; c < 2; ++c) for (int i = 0; i < segs; ++i)
        {
            const Rectangle<float> r (c * w + 2, getHeight() - (i + 1) * sh + 1.3f, w - 4, sh - 2.6f); const bool on = i < shown[c] || (i == shownHold[c] - 1 && shownHold[c] > 0); const float t = (float) i / segs;
            if (on) { g.setColour (gold::rich.withAlpha (.22f)); g.fillRoundedRectangle (r.expanded (2, 1.4f), 2); g.setColour (gold::tone (.56f + .42f * t)); g.fillRoundedRectangle (r, 1.5f); g.setColour (Colours::white.withAlpha (.45f)); g.fillRect (r.withHeight (1).reduced (1, 0)); }
            else { g.setColour (Colour (0xff1d1406)); g.fillRoundedRectangle (r, 1.5f); }
        }
    }
};

//==============================================================================
struct Mic
{
    Path outline, grille, detail, ribbon; Rectangle<float> head;
    Mic()
    {
        // A classic pill-and-facet ribbon mic in a yoke, drawn from scratch as line art. Units are panel pixels around (0, 0) = top centre.
        head = { -48, 6, 96, 150 };
        outline.startNewSubPath (-22, 6); outline.lineTo (22, 6); outline.quadraticTo (40, 9, 48, 32); outline.lineTo (48, 124); outline.quadraticTo (42, 147, 24, 154); outline.lineTo (-24, 154); outline.quadraticTo (-42, 147, -48, 124); outline.lineTo (-48, 32); outline.quadraticTo (-40, 9, -22, 6); outline.closeSubPath();
        for (int i = 0; i < 25; ++i) { const float y = 14 + i * 5.55f; if (y > 74 && y < 87) continue; float hw = 43; if (y < 32) hw = 43 - 18 * std::pow ((32 - y) / 22, 1.7f); if (y > 124) hw = 43 - 17 * std::pow ((y - 124) / 27, 1.7f); for (float d : { -1.0f, 1.0f }) { grille.startNewSubPath (d * 10, y); grille.lineTo (d * hw, y); } }
        detail.addRoundedRectangle (-9.0f, 11, 18, 138, 6); detail.addRoundedRectangle (-51.0f, 73, 102, 15, 4);
        detail.startNewSubPath (-26, 155); detail.lineTo (-31, 168); detail.lineTo (-31, 188); detail.quadraticTo (-30, 197, -20, 198); detail.lineTo (20, 198); detail.quadraticTo (30, 197, 31, 188); detail.lineTo (31, 168); detail.lineTo (26, 155); detail.startNewSubPath (-31, 169); detail.lineTo (31, 169);
        for (float x : { -16.0f, -5.0f, 6.0f, 17.0f }) { detail.startNewSubPath (x, 175); detail.lineTo (x, 191); }
        // yoke, pivots, stand
        detail.startNewSubPath (-55, 80); detail.lineTo (-68, 80); detail.lineTo (-68, 168); detail.quadraticTo (-67, 212, -20, 213); detail.lineTo (20, 213); detail.quadraticTo (67, 212, 68, 168); detail.lineTo (68, 80); detail.lineTo (55, 80);
        detail.startNewSubPath (-61, 90); detail.lineTo (-61, 167); detail.quadraticTo (-60, 205, -20, 206); detail.lineTo (20, 206); detail.quadraticTo (60, 205, 61, 167); detail.lineTo (61, 90);
        for (float d : { -1.0f, 1.0f }) { detail.addEllipse (d * 65 - 9, 71, 18, 18); detail.addEllipse (d * 65 - 3, 77, 6, 6); }
        detail.addRoundedRectangle (-13.0f, 213, 26, 11, 3); detail.addRoundedRectangle (-9.0f, 224, 18, 8, 2);
        for (int i = 0; i <= 44; ++i) { const float y = 16 + i * 2.95f, x = (i & 1 ? 3.6f : -3.6f); i ? ribbon.lineTo (x, y) : ribbon.startNewSubPath (x, y); }
        for (auto* p : { &outline, &grille, &detail, &ribbon }) p->applyTransform (AffineTransform::translation (micX, micTop)); head.translate (micX, micTop);
    }
    void paint (Graphics& g) const
    {
        const Rectangle<float> light (micX - 75, micTop, 150, 235); g.setGradientFill (ColourGradient (Colour (0xff17130c), micX - 45, micTop, Colours::black, micX + 40, micTop + 150, false)); g.fillPath (outline);
        gold::etch (g, grille, 1.5f, light); gold::etch (g, detail, 2.0f, light); gold::etch (g, outline, 3.0f, light);
        g.setColour (Colours::black); g.fillRoundedRectangle (micX - 7, micTop + 13, 14, 134, 5); gold::etch (g, ribbon, 1.3f, light);
        const Rectangle<float> band (micX - 50, micTop + 74, 100, 13); g.setGradientFill (gold::mirror (band)); g.fillRoundedRectangle (band, 3); g.setColour (gold::hot); g.drawRoundedRectangle (band, 3, .8f);
        Path t = gold::textPath ("W.I.S.H", gold::label (11), micX, micTop + 84.4f); g.setColour (Colour (0xff1c1002)); g.fillPath (t);
        gold::sparkle (g, micX - 36, micTop + 20, 10); gold::sparkle (g, micX + 47, micTop + 76, 7);
    }
};

struct RibbonsEditor::Panel final : Component, Timer
{
    RibbonsProcessor& p; APVTS& s; Mic mic; Image bg; float glow = 0, glowShown = -1, limit = 0; bool rv = false, dl = false, sync = true;
    Knob ribbon, body, prox, input, air, pres, output, rvMix, rvSize, rvDecay, rvPre, rvDamp, rvWidth, dlMix, dlTime, dlFb, dlFilter;
    Picker presets, rvPresets; OwnedArray<Key> models; Key fig8, card; SwitchKey lowCut, pad, phase, autoGain, zeroLat, dlSync, dlPing; Power rvOn, dlOn; Meter inM, outM;
    std::unique_ptr<ParameterAttachment> modelA, patternA; TooltipWindow tips { this, 700 };
    static StringArray namesOf (const std::vector<ribbons::Preset>& v) { StringArray a; for (auto& x : v) a.add (x.name); return a; }

    explicit Panel (RibbonsProcessor& pr) : p (pr), s (pr.state),
        ribbon (s, "ribbon", "RIBBON", "How much of the ribbon microphone you hear, from 0% dry to 100% full ribbon"), body (s, "body", "BODY", "Low-end warmth and weight"), prox (s, "proximity", "PROXIMITY", "Distance from the mic. Turn right to move closer; 6 in is neutral"),
        input (s, "input", "INPUT", "Input gain"), air (s, "air", "AIR / SILK", "Smooth high-end sheen that keeps S sounds under control"), pres (s, "presence", "PRESENCE", "Midrange clarity that helps a vocal cut through"), output (s, "output", "OUTPUT", "Output volume. The limiter keeps peaks at -1 dB"),
        rvMix (s, "rvMix", "MIX", "Reverb amount. At 50% dry and reverb are both at full level"), rvSize (s, "rvSize", "SIZE", "Size of the space"), rvDecay (s, "rvDecay", "DECAY", "How long the reverb rings"), rvPre (s, "rvPre", "PRE-DELAY", "Gap before the reverb starts, to keep words clear"), rvDamp (s, "rvDamp", "DAMPING", "Softens the top of the reverb"), rvWidth (s, "rvWidth", "WIDTH", "Stereo width of the reverb"),
        dlMix (s, "dlMix", "MIX", "Echo amount. At 50% dry and echo are both at full level"), dlTime (s, "dlNote", "TIME", "Echo time, in notes with SYNC on or milliseconds with it off"), dlFb (s, "dlFb", "FEEDBACK", "Number of repeats"), dlFilter (s, "dlFilter", "FILTER", "Makes each repeat softer and thinner so it sits behind the vocal"),
        presets (namesOf (ribbons::presets()), "Presets", true), rvPresets (namesOf (ribbons::reverbPresets()), "Reverb presets", false),
        fig8 ("FIGURE-8", "Classic ribbon pattern: open top and full proximity warmth", 1), card ("CARDIOID", "Tighter low end and a more forward sound", 2),
        lowCut (s, "lowCut", "LOW CUT", "Removes rumble below 80 Hz"), pad (s, "pad", "-10 dB PAD", "Lowers a hot input by 10 dB"), phase (s, "phase", "PHASE INVERT", "Flips the polarity"),
        autoGain (s, "autoGain", "AUTO GAIN", "Sets a healthy level by itself and keeps volume even while you shape the tone"), zeroLat (s, "zeroLat", "ZERO LATENCY", "No delay at all, for recording. Turn off for the smoothest limiting when mixing"),
        dlSync (s, "dlSync", "SYNC", "Locks the echo to your song's tempo"), dlPing (s, "dlPing", "PING-PONG", "Bounces the echo left and right"), rvOn (s, "rvOn", "Reverb"), dlOn (s, "dlOn", "Echo"), inM (pr.inPeak), outM (pr.outPeak)
    {
        setSize (W, H); setOpaque (true);
        for (Component* c : std::initializer_list<Component*> { &ribbon, &body, &prox, &input, &air, &pres, &output, &rvMix, &rvSize, &rvDecay, &rvPre, &rvDamp, &rvWidth, &dlMix, &dlTime, &dlFb, &dlFilter, &presets, &rvPresets, &fig8, &card, &lowCut, &pad, &phase, &autoGain, &zeroLat, &dlSync, &dlPing, &rvOn, &dlOn, &inM, &outM }) addAndMakeVisible (c);
        presets.get = [this] { return p.preset.load(); }; presets.pick = [this] (int i) { p.loadPreset (i); rvPresets.repaint(); }; rvPresets.placeholder = "Reverb Preset"; rvPresets.get = [this] { return p.reverbPreset.load(); }; rvPresets.pick = [this] (int i) { p.loadReverbPreset (i); };
        for (int i = 0; i < 5; ++i) { auto* k = models.add (new Key (i == 4 ? String ("W.I.S.H SIGNATURE") : String (ribbons::modelNames[i]).toUpperCase(), "Microphone model")); k->onClick = [this, i] { modelA->setValueAsCompleteGesture ((float) i); }; addAndMakeVisible (k); }
        modelA = std::make_unique<ParameterAttachment> (*s.getParameter ("model"), [this] (float v) { for (int i = 0; i < 5; ++i) models[i]->setToggleState (i == roundToInt (v), dontSendNotification); }); modelA->sendInitialUpdate();
        fig8.onClick = [this] { patternA->setValueAsCompleteGesture (0); }; card.onClick = [this] { patternA->setValueAsCompleteGesture (1); };
        patternA = std::make_unique<ParameterAttachment> (*s.getParameter ("pattern"), [this] (float v) { fig8.setToggleState (v < .5f, dontSendNotification); card.setToggleState (v >= .5f, dontSendNotification); }); patternA->sendInitialUpdate();

        presets.setBounds (40, 42, 312, 44); autoGain.setBounds (944, 42, 142, 44); zeroLat.setBounds (1090, 42, 150, 44); autoGain.fontMax = zeroLat.fontMax = 14;
        for (int i = 0; i < 5; ++i) { models[i]->setBounds (150 + i * 196, 126, 196, 42); models[i]->fontMax = 16; }
        body.setBounds (110, 202, 180, 196); prox.setBounds (302, 202, 180, 196); input.setBounds (110, 438, 180, 196); fig8.setBounds (304, 474, 176, 48); card.setBounds (304, 530, 176, 48);
        air.setBounds (798, 202, 180, 196); pres.setBounds (990, 202, 180, 196); output.setBounds (990, 438, 180, 196); lowCut.setBounds (802, 450, 172, 46); pad.setBounds (802, 502, 172, 46); phase.setBounds (802, 554, 172, 46); for (auto* k : { &lowCut, &pad, &phase }) k->fontMax = 16;
        ribbon.setBounds (532, 455, 216, 221); inM.setBounds (52, 218, 34, 400); outM.setBounds (1194, 218, 34, 400);
        rvOn.setBounds (44, 708, 46, 46); rvPresets.setBounds (440, 712, 210, 38); int x = 40; for (auto* k : { &rvMix, &rvSize, &rvDecay, &rvPre, &rvDamp, &rvWidth }) { k->setBounds (x, 760, 104, 138); x += 103; }
        dlOn.setBounds (694, 708, 46, 46); dlSync.setBounds (992, 711, 100, 40); dlPing.setBounds (1096, 711, 140, 40); dlSync.fontMax = dlPing.fontMax = 14; x = 696; for (auto* k : { &dlMix, &dlTime, &dlFb, &dlFilter }) { k->setBounds (x, 760, 124, 138); x += 138; }
        refresh (true); startTimerHz (30);
    }
    ~Panel() override { stopTimer(); }
    void refresh (bool force)
    {
        const bool r = p.value ("rvOn") > .5f, d = p.value ("dlOn") > .5f, y = p.value ("dlSync") > .5f;
        if (r != rv || force) { rv = r; for (auto* k : { &rvMix, &rvSize, &rvDecay, &rvPre, &rvDamp, &rvWidth }) k->setAlpha (r ? 1.0f : .5f); }
        if (d != dl || force) { dl = d; for (Component* k : std::initializer_list<Component*> { &dlMix, &dlTime, &dlFb, &dlFilter, &dlSync, &dlPing }) k->setAlpha (d ? 1.0f : .5f); }
        if (y != sync || force) { sync = y; dlTime.attach (s, y ? "dlNote" : "dlTime"); }
    }
    void timerCallback() override
    {
        const float lv = Meter::pos (jmax (p.outPeak[0].load(), p.outPeak[1].load())); inM.tick(); outM.tick(); refresh (false); presets.repaint(); rvPresets.repaint();
        glow += (lv - glow) * (lv > glow ? .5f : .14f); if (std::abs (glow - glowShown) > .012f) { glowShown = glow; repaint (mic.head.expanded (6).toNearestInt()); }
        const float l = p.limitDb.exchange (0); const float old = limit; limit = jmax (l, limit * .8f); if (limit < .02f) limit = 0; if (old != limit) repaint (1180, 628, 64, 20);
    }
    void drawBackground (Graphics& g)
    {
        g.fillAll (Colours::black); const Rectangle<float> all (0, 0, W, H);
        Path frame; frame.addRoundedRectangle (all.reduced (6), 26); g.setGradientFill (ColourGradient (Colour (0xff080706), 0, 0, Colours::black, 0, H * .3f, false)); g.fillPath (frame);
        { Graphics::ScopedSaveState ss (g); g.reduceClipRegion (frame);                                             // piano-gloss reflections
          Path a; a.addQuadrilateral (120, 0, 520, 0, 190, H, -210, H); g.setGradientFill (ColourGradient (Colours::white.withAlpha (.045f), 0, 0, Colours::white.withAlpha (.0f), 0, H * .8f, false)); g.fillPath (a);
          Path b; b.addQuadrilateral (1010, 0, 1070, 0, 740, H, 680, H); g.setGradientFill (ColourGradient (Colours::white.withAlpha (.04f), 0, 0, Colours::white.withAlpha (0.0f), 0, H * .7f, false)); g.fillPath (b);
          g.setGradientFill (ColourGradient (gold::rich.withAlpha (.10f), W * .5f, 60, gold::rich.withAlpha (0.0f), W * .5f + 400, 60, true)); g.fillRect (0, 0, W, 460); }
        const auto fr = all.reduced (7); g.setColour (gold::deep); g.drawRoundedRectangle (fr, 25, 6.5f); g.setGradientFill (gold::sweep (fr)); g.drawRoundedRectangle (fr, 25, 4.0f); g.setColour (gold::hot.withAlpha (.6f)); g.drawRoundedRectangle (fr.expanded (1.2f), 26, .8f); g.setColour (gold::mid.withAlpha (.6f)); g.drawRoundedRectangle (all.reduced (15), 19, 1);
        // name plate
        const auto name = gold::textPath ("RIBBONS", gold::title (72), micX + 34, 81); gold::engrave (g, name, 1.5f, true); const auto nb = name.getBounds(); gold::drawBow (g, nb.getX() - 45, 52, 27);
        gold::sparkle (g, nb.getX() + 12, nb.getY() + 3, 15); gold::sparkle (g, nb.getRight() - 14, nb.getBottom() - 8, 11);
        gold::engrave (g, gold::textPath ("W.I.S.H", gold::title (25), micX, 113), .9f, true);
        for (float d : { -1.0f, 1.0f }) { const float a = micX + d * 80, b = micX + d * 200; g.setGradientFill (ColourGradient (gold::bright, a, 0, gold::mid.withAlpha (0.0f), b, 0, false)); g.fillRect (Rectangle<float>::leftTopRightBottom (jmin (a, b), 103.5f, jmax (a, b), 105)); }
        // panels
        gold::panel (g, { 28, 176, 1224, 512 }, 18); gold::panel (g, { 28, 698, 634, 208 }, 16); gold::panel (g, { 680, 698, 572, 208 }, 16);
        for (float mx : { 48.0f, 1190.0f }) { const Rectangle<float> r (mx, 213, 42, 410); g.setColour (Colours::black); g.fillRoundedRectangle (r, 6); g.setGradientFill (gold::sweep (r)); g.drawRoundedRectangle (r, 6, 1.3f); }
        gold::engrave (g, gold::textPath ("IN", gold::label (16), 69, 205), .7f); gold::engrave (g, gold::textPath ("OUT", gold::label (16), 1211, 205), .7f);
        g.setColour (gold::mid); g.setFont (gold::digits (11)); for (int db : { 0, -12, -24, -36 }) { const float y = 218 + 400 * (float) -db / 48 + 5; g.drawText (String (db), Rectangle<float> (97, y - 7, 24, 14), Justification::centredLeft); g.drawText (String (db), Rectangle<float> (1158, y - 7, 25, 14), Justification::centredRight); }
        g.setGradientFill (ColourGradient (gold::rich.withAlpha (.12f), micX, micTop + 90, gold::rich.withAlpha (0.0f), micX, micTop + 235, true)); g.fillEllipse (micX - 145, micTop - 55, 290, 290);
        mic.paint (g);
        gold::engrave (g, gold::textPath ("CLASSIC RETRO", gold::title (22), micX, 449), 1.0f, true);
        gold::engrave (g, gold::textPath ("REVERB", gold::title (25), 150, 740), .9f); gold::engrave (g, gold::textPath ("ECHO", gold::title (25), 783, 740), .9f); 
        for (auto c : { Point<float> (44, 192), Point<float> (1236, 192), Point<float> (44, 672), Point<float> (1236, 672) }) { const Rectangle<float> r (c.x - 5, c.y - 5, 10, 10); g.setGradientFill (gold::mirror (r)); g.fillEllipse (r); g.setColour (gold::deep); g.drawLine (c.x - 3, c.y - 2, c.x + 3, c.y + 2, 1.5f); }
    }
    void paint (Graphics& g) override
    {
        const float sc = jmax (.5f, g.getInternalContext().getPhysicalPixelScaleFactor()); const int w = roundToInt (W * sc), h = roundToInt (H * sc);
        if (! bg.isValid() || bg.getWidth() != w) { bg = Image (Image::RGB, w, h, true); Graphics b (bg); b.addTransform (AffineTransform::scale ((float) w / W, (float) h / H)); drawBackground (b); }
        g.drawImage (bg, getLocalBounds().toFloat());
        if (glow > .02f) { const auto r = mic.head; Graphics::ScopedSaveState ss (g); g.reduceClipRegion (mic.outline); g.setGradientFill (ColourGradient (gold::bright.withAlpha (.42f * glow), r.getCentreX(), r.getCentreY(), gold::rich.withAlpha (0.0f), r.getCentreX(), r.getBottom() + 14, true)); g.fillRect (r); }
        const bool on = limit > .05f; g.setColour (on ? gold::hot : gold::dark); g.setFont (gold::digits (11)); g.drawText (on ? "-" + String (limit, 1) + " dB" : "LIMIT", Rectangle<float> (1180, 628, 64, 20), Justification::centred);
    }
};

RibbonsEditor::RibbonsEditor (RibbonsProcessor& pr) : AudioProcessorEditor (pr), proc (pr), look (std::make_unique<Look>())
{
    panel = std::make_unique<Panel> (pr); setLookAndFeel (look.get()); addAndMakeVisible (*panel); panel->setLookAndFeel (look.get()); setOpaque (true);
    setResizable (true, true); getConstrainer()->setFixedAspectRatio ((double) W / H); setResizeLimits (760, 760 * H / W, 2560, 2560 * H / W);
    const int w = proc.uiWidth; setSize (w, roundToInt (w * (double) H / W));
}
RibbonsEditor::~RibbonsEditor() { panel->setLookAndFeel (nullptr); panel.reset(); setLookAndFeel (nullptr); }
void RibbonsEditor::paint (Graphics& g) { g.fillAll (Colours::black); }
void RibbonsEditor::resized() { if (panel) { panel->setTransform (AffineTransform::scale ((float) getWidth() / W, (float) getHeight() / H)); proc.uiWidth = getWidth(); } }
