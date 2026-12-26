#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <BinaryData.h>

/** Polished gold on pitch black: every surface in the plugin is drawn by these functions, so it is sharp at any size. */
namespace gold
{
using namespace juce;
inline const Colour deep (0xff3a2204), dark (0xff7a4a0a), mid (0xffc98d1e), rich (0xffe9b53a), bright (0xffffe08a), hot (0xfffff6d2), ink (0xff000000);

struct Fonts
{
    Typeface::Ptr bold  = Typeface::createSystemTypefaceFor (BinaryData::CinzelBold_ttf, BinaryData::CinzelBold_ttfSize);
    Typeface::Ptr black = Typeface::createSystemTypefaceFor (BinaryData::CinzelBlack_ttf, BinaryData::CinzelBlack_ttfSize);
    Typeface::Ptr text  = Typeface::createSystemTypefaceFor (BinaryData::PoppinsSemiBold_ttf, BinaryData::PoppinsSemiBold_ttfSize);
};
inline Fonts& fonts() { static SharedResourcePointer<Fonts> f; return *f; }
inline Font label (float h) { return Font (FontOptions (fonts().bold)).withHeight (h).withExtraKerningFactor (.06f); }
inline Font title (float h) { return Font (FontOptions (fonts().black)).withHeight (h).withExtraKerningFactor (.10f); }
inline Font digits (float h) { return Font (FontOptions (fonts().text)).withHeight (h); }

/** Luminance 0..1 to a real gold tone: brown shadows, saturated body, near-white glints. */
inline Colour tone (float t)
{
    struct S { float p; uint8 r, g, b; }; static const S s[] = { { 0, 14, 7, 1 }, { .2f, 70, 40, 6 }, { .42f, 158, 101, 16 }, { .6f, 219, 160, 38 }, { .76f, 249, 208, 92 }, { .89f, 255, 238, 168 }, { 1, 255, 253, 240 } };
    t = jlimit (0.0f, 1.0f, t); int i = 1; while (i < 6 && t > s[i].p) ++i; const auto &a = s[i - 1], &b = s[i]; const float f = (t - a.p) / (b.p - a.p);
    return Colour ((uint8) (a.r + f * (b.r - a.r)), (uint8) (a.g + f * (b.g - a.g)), (uint8) (a.b + f * (b.b - a.b)));
}
/** Mirror-polished gold with a horizon line, like a bar of metal reflecting a studio. */
inline ColourGradient mirror (Rectangle<float> r)
{
    ColourGradient g (Colour (0xfffff4c4), r.getX(), r.getY(), Colour (0xffa66d14), r.getX(), r.getBottom(), false);
    g.addColour (.2, Colour (0xfff7cf5e)); g.addColour (.44, Colour (0xffc58a1c)); g.addColour (.5, Colour (0xff845208)); g.addColour (.53, Colour (0xfffff0b4)); g.addColour (.74, Colour (0xffeab43c)); return g;
}
/** Polished gold for lit keys: bright and even in the middle, so dark lettering stays easy to read. */
inline ColourGradient keyGold (Rectangle<float> r)
{
    ColourGradient g (Colour (0xffc48a1e), r.getX(), r.getY(), Colour (0xff9a6412), r.getX(), r.getBottom(), false);
    g.addColour (.1, Colour (0xfffff3c0)); g.addColour (.3, Colour (0xfff9d56a)); g.addColour (.62, Colour (0xfff0c24a)); g.addColour (.86, Colour (0xffcf942a)); return g;
}
/** A gold line that catches light along its length. */
inline ColourGradient sweep (Rectangle<float> r)
{
    ColourGradient g (Colour (0xff8a570c), r.getX(), r.getY(), Colour (0xff8a570c), r.getRight(), r.getBottom(), false);
    g.addColour (.12, Colour (0xffffe58f)); g.addColour (.24, Colour (0xffb67a16)); g.addColour (.42, Colour (0xfff5c94f)); g.addColour (.5, Colour (0xfffffae0)); g.addColour (.58, Colour (0xfff5c94f)); g.addColour (.78, Colour (0xff9c6510)); g.addColour (.9, Colour (0xffffe08a)); return g;
}
/** Letters or shapes cut into the panel and filled with polished gold. */
inline void engrave (Graphics& g, const Path& p, float depth, bool glow = false)
{
    if (glow) for (float w : { 14.0f, 9.0f, 5.0f }) { g.setColour (rich.withAlpha (.05f)); g.strokePath (p, PathStrokeType (w * depth, PathStrokeType::curved)); }
    g.setColour (Colour (0xff2a1a04)); g.fillPath (p, AffineTransform::translation (0, -depth));               // shaded upper wall of the cut
    g.setColour (hot.withAlpha (.35f)); g.fillPath (p, AffineTransform::translation (0, depth * .8f));         // lit lower lip
    g.setGradientFill (mirror (p.getBounds())); g.fillPath (p);
    g.setColour (hot.withAlpha (.55f)); g.strokePath (p, PathStrokeType (depth * .35f));
}
inline Path textPath (const String& t, Font f, float cx, float baseline)
{ GlyphArrangement a; a.addLineOfText (f, t, 0, 0); Path p; a.createPath (p); const auto b = p.getBounds(); p.applyTransform (AffineTransform::translation (cx - b.getCentreX(), baseline)); return p; }
/** An engraved line drawing: dark groove, gold inlay, bright edge. */
inline void etch (Graphics& g, const Path& p, float w, Rectangle<float> light)
{
    const PathStrokeType s (w, PathStrokeType::curved, PathStrokeType::rounded), wide (w * 2.1f, PathStrokeType::curved, PathStrokeType::rounded), thin (w * .3f, PathStrokeType::curved, PathStrokeType::rounded);
    g.setColour (Colour (0xff201303)); g.strokePath (p, wide); g.setColour (bright.withAlpha (.30f)); g.strokePath (p, s, AffineTransform::translation (w * .45f, w * .6f));
    g.setGradientFill (sweep (light)); g.strokePath (p, s); g.setColour (hot.withAlpha (.75f)); g.strokePath (p, thin, AffineTransform::translation (-w * .14f, -w * .18f));
}
inline void sparkle (Graphics& g, float x, float y, float r)
{
    g.setGradientFill (ColourGradient (hot.withAlpha (.55f), x, y, hot.withAlpha (0.0f), x + r * .6f, y, true)); g.fillEllipse (x - r * .6f, y - r * .6f, r * 1.2f, r * 1.2f);
    Path p; p.addStar ({ x, y }, 4, r * .07f, r, 0); g.setColour (Colours::white); g.fillPath (p);
}
/** Raised black glass panel with a polished gold rim. */
inline void panel (Graphics& g, Rectangle<float> r, float c)
{
    g.setGradientFill (ColourGradient (Colour (0xff090807), r.getX(), r.getY(), Colours::black, r.getX(), r.getY() + r.getHeight() * .4f, false)); g.fillRoundedRectangle (r, c);
    { Graphics::ScopedSaveState s (g); Path clip; clip.addRoundedRectangle (r, c); g.reduceClipRegion (clip); Path sh; sh.addQuadrilateral (r.getX(), r.getY(), r.getX() + r.getWidth() * .46f, r.getY(), r.getX() + r.getWidth() * .3f, r.getBottom(), r.getX(), r.getBottom());
      g.setGradientFill (ColourGradient (Colours::white.withAlpha (.04f), r.getX(), r.getY(), Colours::white.withAlpha (.0f), r.getX(), r.getBottom(), false)); g.fillPath (sh); }
    g.setColour (Colours::black); g.drawRoundedRectangle (r.expanded (1.5f), c + 1.5f, 2.0f); g.setGradientFill (sweep (r)); g.drawRoundedRectangle (r, c, 1.7f); g.setColour (gold::dark.withAlpha (.45f)); g.drawRoundedRectangle (r.reduced (4), c - 3, .8f);
}
inline Path bow (float cx, float cy, float s)
{
    Path p;
    for (float d : { -1.0f, 1.0f })
    {
        Path w; w.startNewSubPath (0, -.08f); w.cubicTo (.25f * d, -.55f, .85f * d, -.78f, 1.0f * d, -.5f); w.cubicTo (1.1f * d, -.2f, 1.1f * d, .22f, .98f * d, .42f); w.cubicTo (.8f * d, .62f, .25f * d, .35f, 0, .08f); w.closeSubPath();
        w.startNewSubPath (.02f * d, .1f); w.cubicTo (.2f * d, .4f, .3f * d, .75f, .62f * d, 1.05f); w.lineTo (.62f * d, .82f); w.lineTo (.86f * d, .86f); w.cubicTo (.6f * d, .62f, .42f * d, .35f, .16f * d, .08f); w.closeSubPath(); p.addPath (w);
    }
    p.applyTransform (AffineTransform::scale (s).translated (cx, cy)); return p;
}
inline void drawBow (Graphics& g, float cx, float cy, float s)
{
    engrave (g, bow (cx, cy, s), 1.2f, true); Path f; for (float d : { -1.0f, 1.0f }) { f.startNewSubPath (.16f * d, 0); f.quadraticTo (.45f * d, -.2f, .74f * d, -.24f); f.startNewSubPath (.16f * d, .05f); f.quadraticTo (.45f * d, .1f, .72f * d, .16f); }
    f.applyTransform (AffineTransform::scale (s).translated (cx, cy)); g.setColour (deep.withAlpha (.8f)); g.strokePath (f, PathStrokeType (s * .055f, PathStrokeType::curved, PathStrokeType::rounded));
    const Rectangle<float> k (cx - s * .17f, cy - s * .2f, s * .34f, s * .42f); g.setColour (deep); g.fillRoundedRectangle (k.expanded (1.3f), s * .12f); g.setGradientFill (mirror (k)); g.fillRoundedRectangle (k, s * .11f); g.setColour (hot); g.drawRoundedRectangle (k, s * .11f, .7f);
}

/** Solid gold knob, shaded per pixel: knurled skirt, polished chamfer, spun-metal cap. */
inline Image knob (int px, float angle, bool lit)
{
    Image img (Image::ARGB, px, px, true); Image::BitmapData d (img, Image::BitmapData::writeOnly); const float c = px * .5f, R = c - 1.0f, aa = 1.2f / R; const int teeth = 60;
    const float sa = std::sin (angle), ca = -std::cos (angle);
    auto band = [aa] (float r, float a, float b) { return jlimit (0.0f, 1.0f, (r - a) / aa + .5f) * jlimit (0.0f, 1.0f, (b - r) / aa + .5f); };
    for (int y = 0; y < px; ++y) for (int x = 0; x < px; ++x)
    {
        const float dx = (x + .5f - c) / R, dy = (y + .5f - c) / R, r = std::sqrt (dx * dx + dy * dy); if (r > 1 + aa) continue;
        const float a = std::atan2 (dy, dx), key = std::cos (a + 2.2f);                                            // light from the upper left
        const float toothPhase = (a - angle) * teeth, tooth = .5f + .5f * std::cos (toothPhase), slope = std::sin (toothPhase);
        const float edge = 1.0f - .025f * (1 - tooth); float L = 0;
        const float skirt = .40f + .24f * key + .16f * std::cos (2 * (a + 2.2f)) + .24f * (tooth - .5f) * 2 * (.6f + .4f * std::abs (key)) + .13f * slope * std::sin (a + 2.2f) - .28f * jmax (0.0f, (r - .93f) / .07f);
        L += skirt * jlimit (0.0f, 1.0f, (r - .79f) / aa + .5f);
        L = L * (1 - band (r, .755f, .80f)) + .06f * band (r, .755f, .80f);                                       // shadow line under the cap
        const float ch = .56f + .46f * key; const float bc = band (r, .69f, .76f); L = L * (1 - bc) + ch * bc;
        const float cap = jlimit (0.0f, 1.0f, (.69f - r) / aa + .5f);
        if (cap > 0)
        {
            const float l1 = std::pow (std::abs (std::cos (a + 2.2f)), 9.0f), l2 = std::pow (std::abs (std::cos (a + .75f)), 26.0f), l3 = std::pow (std::abs (std::cos (a + 2.75f)), 60.0f);
            float m = .43f + .40f * l1 * (.72f + .28f * key) + .20f * l2 + .14f * l3 + .018f * std::sin (r * R * 2.4f) - .10f * dy + .05f * (1 - r);
            const float along = dx * sa + dy * ca, across = std::abs (dx * ca - dy * sa);                          // pointer notch
            const float n = jlimit (0.0f, 1.0f, (.048f - across) / aa + .5f) * jlimit (0.0f, 1.0f, (along - .27f) / aa + .5f) * jlimit (0.0f, 1.0f, (.64f - along) / aa + .5f);
            const float rim = jlimit (0.0f, 1.0f, (.075f - across) / aa + .5f) * jlimit (0.0f, 1.0f, (along - .24f) / aa + .5f) * jlimit (0.0f, 1.0f, (.67f - along) / aa + .5f);
            m = m * (1 - rim) + .95f * rim; m = m * (1 - n) + .02f * n; L = L * (1 - cap) + m * cap;
        }
        d.setPixelColour (x, y, tone (L + (lit ? .05f : 0)).withAlpha (jlimit (0.0f, 1.0f, (edge - r) / aa + .5f)));
    }
    return img;
}
} // namespace gold
