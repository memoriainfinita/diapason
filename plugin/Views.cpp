// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Views.h"

#include <algorithm>
#include <cmath>

namespace
{
constexpr float kPi = juce::MathConstants<float>::pi;

// Brightness of a ring from its phase uncertainty, as Strobie does it: full below 0.16 rad,
// dark from 0.4 rad.
float brightness (double phase_sd)
{
    return static_cast<float> (juce::jlimit (0.0, 1.0, (0.4 - phase_sd) / 0.24));
}

class TextValue : public juce::AccessibilityTextValueInterface
{
public:
    explicit TextValue (TextValueComponent& c) : owner (c) {}
    bool isReadOnly() const override { return true; }
    juce::String getCurrentValueAsString() const override { return owner.accessibleText(); }
    void setValueAsString (const juce::String&) override {}

private:
    TextValueComponent& owner;
};

// The arc's rings, from the centre out, at scale s: the disc (radius), a thin metal ring, the
// meter band that carries the scale and the needle, and an outer metal ring.
struct ArcRadii
{
    float disc, bandIn, bandOut, outer;
    ArcRadii (float radius, float s)
        : disc (radius), bandIn (radius + 5.0f * s), bandOut (radius + 35.0f * s), outer (radius + 38.5f * s) {}
};

// The disc's radius, as a share of the panel's width: the arc fills the panel between the corners
// that hold DROP and the keys.
constexpr float kDiscShare = 0.41f;

// The line under the arc (A4, the arrows and the diamond, the ring numbers): its height below the
// arc's flat edge, at scale 1.
constexpr float kUnderGap = 38.0f;

// The arrows and the diamond on that line: the arrows' size against their first drawing, and the
// diamond's half-diagonal, lit and flat, at scale 1.
constexpr float kArrowScale = 1.4f;
constexpr float kDiamondLit = 21.0f, kDiamondFlat = 12.5f;

juce::Path halfDisc (float cx, float cy, float r)
{
    juce::Path p;
    p.addPieSegment (cx - r, cy - r, 2.0f * r, 2.0f * r, -juce::MathConstants<float>::halfPi,
                     juce::MathConstants<float>::halfPi, 0.0f);
    p.closeSubPath();
    return p;
}

// A point at angle `a` (radians, counter-clockwise from the right, as in mathematics) on a circle
// centred at (cx, cy) in screen coordinates.
juce::Point<float> polar (float cx, float cy, float radius, float a)
{
    return { cx + radius * std::cos (a), cy - radius * std::sin (a) };
}

// JUCE pie angles start at 12 o'clock and go clockwise.
float pieAngle (float a) { return kPi * 0.5f - a; }

// A D: the half disc of radius r over a flat edge d below its centre, the two lower corners rounded.
juce::Path dShape (float cx, float cy, float r, float d, float rc)
{
    rc = std::min (rc, d);
    juce::Path p;
    p.startNewSubPath (cx - r, cy);
    p.addCentredArc (cx, cy, r, r, 0.0f, -kPi * 0.5f, kPi * 0.5f);
    p.lineTo (cx + r, cy + d - rc);
    p.addCentredArc (cx + r - rc, cy + d - rc, rc, rc, 0.0f, kPi * 0.5f, kPi);
    p.lineTo (cx - r + rc, cy + d);
    p.addCentredArc (cx - r + rc, cy + d - rc, rc, rc, 0.0f, kPi, kPi * 1.5f);
    p.closeSubPath();
    return p;
}

// A radial gradient whose stops run from radius r0 to radius r1 around the centre.
juce::ColourGradient annulus (juce::Point<float> c, float r0, float r1, std::initializer_list<std::pair<float, juce::Colour>> stops)
{
    juce::ColourGradient gr;
    gr.point1 = c;
    gr.point2 = c.translated (r1, 0.0f);
    gr.isRadial = true;
    gr.addColour (0.0, stops.begin()->second);
    for (const auto& [t, col] : stops)
        gr.addColour ((r0 + t * (r1 - r0)) / r1, col);
    return gr;
}

// The turned metal of the arc's rings and the pilots' bezels: bright at the upper left, falling
// off toward the lower right.
juce::ColourGradient turnedMetal (float cx, float rad, float top, float bottom)
{
    juce::ColourGradient gr;
    gr.point1 = { cx - rad, top };
    gr.point2 = { cx + rad * 0.6f, bottom };
    gr.isRadial = false;
    gr.addColour (0.0, juce::Colour (0xfff4f3ee));
    gr.addColour (0.45, juce::Colour (0xffbdbcb5));
    gr.addColour (1.0, juce::Colour (0xff6f6e69));
    return gr;
}

juce::Path arcPath (float cx, float cy, float r, float from, float to)
{
    juce::Path p;
    p.addCentredArc (cx, cy, r, r, 0.0f, from, to, true);
    return p;
}

// The scale spans 80 degrees either side, so its ends stand clear of the flat edge.
constexpr float kScaleSpan = 80.0f / 90.0f;
} // namespace

std::unique_ptr<juce::AccessibilityHandler> TextValueComponent::createAccessibilityHandler()
{
    return std::make_unique<juce::AccessibilityHandler> (
        *this, juce::AccessibilityRole::staticText, juce::AccessibilityActions{},
        juce::AccessibilityHandler::Interfaces { std::make_unique<TextValue> (*this) });
}

double needleDegrees (double cents)
{
    static constexpr double c[] { 0.0, 1.0, 2.0, 5.0, 10.0, 20.0, 50.0 };
    static constexpr double d[] { 0.0, 15.0, 28.0, 45.0, 60.0, 75.0, 90.0 };
    const double a = std::abs (cents);
    double deg = 90.0;
    for (int i = 1; i < 7; ++i)
        if (a <= c[i])
        {
            deg = d[i - 1] + (d[i] - d[i - 1]) * (a - c[i - 1]) / (c[i] - c[i - 1]);
            break;
        }
    return cents < 0.0 ? -deg : deg;
}

// ------------------------------------------------------------------------------------------ arc

void ArcView::paint (juce::Graphics& g)
{
    const auto& pal = look.palette();
    const float s = look.scale();
    const auto b = getLocalBounds().toFloat();
    const float radius = kDiscShare * b.getWidth();
    const ArcRadii rr (radius, s);
    const float cx = b.getCentreX();
    const float cy = b.getY() + 12.0f * s + rr.outer; // the flat edge
    const float r0 = 0.40f * radius;
    const float ringW = (radius - r0) / diapason::kStrobeBands;
    const auto white = [] (float a) { return juce::Colours::white.withAlpha (a); };
    const auto black = [] (float a) { return juce::Colours::black.withAlpha (a); };

    if (pal.lit)
    {
        // A meter housing of turned metal standing on a foot along the flat edge, its corners
        // rounded; the meter band behind smoked glass; a thin metal ring; the window onto the disc.
        g.setColour (black (0.4f));
        g.fillPath (dShape (cx, cy, rr.outer + 0.8f * s, 7.8f * s, 6.8f * s), juce::AffineTransform::translation (0.8f * s, 2.4f * s));
        const auto housing = dShape (cx, cy, rr.outer, 7.0f * s, 6.0f * s);
        g.setGradientFill (turnedMetal (cx, rr.outer, cy - rr.outer, cy + 7.0f * s));
        g.fillPath (housing);
        g.setColour (black (0.6f));
        g.strokePath (housing, juce::PathStrokeType (0.5f * s));
        g.setColour (white (0.65f));
        g.strokePath (arcPath (cx, cy, rr.outer - 0.6f * s, -kPi * 0.4f, kPi * 0.25f), juce::PathStrokeType (0.7f * s));
        g.setColour (white (0.35f));
        g.drawLine (cx - rr.outer + 6.0f * s, cy + 6.4f * s, cx + rr.outer - 6.0f * s, cy + 6.4f * s, 0.6f * s);

        // the meter band: a printed face lit from behind, as on a lit panel meter. Warm cream,
        // brightest at the top where the lamp is, deepening to amber toward the arc's ends and the
        // band's edges and shaded along the flat edge; the paper has the key caps' fine grain.
        // Or smoked glass, clouded and darker toward its edges. Either reaches down into the band's
        // rounded foot below the flat edge.
        g.setColour (juce::Colour (0xff0a0806));
        g.fillPath (dShape (cx, cy, rr.bandOut + 0.8f * s, 5.2f * s, 4.6f * s));
        const auto band = dShape (cx, cy, rr.bandOut, 4.4f * s, 3.8f * s);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2a2014), cx, cy - rr.bandOut, juce::Colour (0xff150f09), cx, cy, false));
        g.fillPath (band);
        {
            juce::Graphics::ScopedSaveState keep (g);
            g.reduceClipRegion (band);
            const juce::Rectangle<float> upper (cx - rr.bandOut, cy - rr.bandOut, 2.0f * rr.bandOut, rr.bandOut + 5.0f * s);
            if (meterFace == Preferences::MeterFace::glass)
            {
                g.setTiledImageFill (look.smokeTile(), 0, 0, 1.0f);
                g.fillRect (upper);
                g.setGradientFill (annulus ({ cx, cy }, rr.bandIn, rr.bandOut,
                                            { { 0.0f, black (0.35f) }, { 0.35f, juce::Colour (static_cast<juce::uint8> (120), 70, 20, 0.10f) },
                                              { 0.7f, black (0.0f) }, { 1.0f, black (0.6f) } }));
                g.fillRect (upper);
            }
            else
            {
                const float lampY = cy - rr.bandOut * 0.75f;
                // in the disc's light: its colour paled toward the lamp and deepened toward the edges
                const bool inDiscLight = meterFace == Preferences::MeterFace::disc;
                const auto hot = inDiscLight ? pal.discLight.interpolatedWith (juce::Colours::white, 0.35f) : juce::Colour (0xfffff1c8);
                const auto deep = inDiscLight ? pal.discLight.darker (0.3f) : juce::Colour (0xffe6a548);
                g.setGradientFill (juce::ColourGradient (hot, cx, lampY, deep, cx, lampY + rr.bandOut * 1.25f, true));
                g.fillRect (upper);
                g.setTiledImageFill (look.grainTile(), 0, 0, 0.35f);
                g.fillRect (upper);
                const auto umber = [] (float a) { return juce::Colour (static_cast<juce::uint8> (90), 40, 0, a); };
                g.setGradientFill (annulus ({ cx, cy }, rr.bandIn, rr.bandOut,
                                            { { 0.0f, umber (0.45f) }, { 0.18f, umber (0.0f) }, { 0.8f, umber (0.0f) },
                                              { 1.0f, juce::Colour (static_cast<juce::uint8> (70), 30, 0, 0.55f) } }));
                g.fillRect (upper);
                const juce::Colour shade (0xff3a1a00);
                g.setGradientFill (juce::ColourGradient (shade.withAlpha (0.0f), cx, cy - 30.0f * s, shade.withAlpha (0.45f), cx, cy, false));
                g.fillRect (juce::Rectangle<float> (cx - rr.bandOut, cy - 30.0f * s, 2.0f * rr.bandOut, 35.0f * s));
            }
        }

        // the thin ring between band and disc: its shadow on the band, metal, a bright upper edge
        g.setColour (black (0.55f));
        g.fillPath (dShape (cx, cy, rr.bandIn + 1.0f * s, 3.4f * s, 3.2f * s), juce::AffineTransform::translation (0.5f * s, 1.4f * s));
        g.setGradientFill (turnedMetal (cx, rr.bandIn, cy - rr.bandIn, cy + 3.0f * s));
        g.fillPath (dShape (cx, cy, rr.bandIn, 3.0f * s, 3.0f * s));
        g.setColour (white (0.6f));
        g.strokePath (arcPath (cx, cy, rr.bandIn - 0.4f * s, -kPi * 0.4f, kPi * 0.25f), juce::PathStrokeType (0.5f * s));
        g.setColour (juce::Colour (0xff060505)); // the seam
        g.fillPath (dShape (cx, cy, radius + 1.4f * s, 2.2f * s, 2.2f * s));
        g.setColour (pal.discWindow);
        g.fillPath (dShape (cx, cy, radius + 0.6f * s, 1.5f * s, 1.5f * s));
    }
    else
    {
        g.setColour (pal.discWindow);
        g.fillPath (halfDisc (cx, cy, radius + 3.0f * s));
        // the meter band as a printed outline
        juce::Path outline;
        outline.addCentredArc (cx, cy, rr.bandOut, rr.bandOut, 0.0f, -kPi * 0.5f, kPi * 0.5f, true);
        g.setColour (pal.frame);
        g.strokePath (outline, juce::PathStrokeType (std::max (1.0f, s)));
        g.drawLine (cx - rr.bandOut, cy, cx + rr.bandOut, cy, std::max (1.0f, s));
    }

    paintRings (g, cx, cy, r0, ringW);

    if (pal.lit)
    {
        {
            juce::Graphics::ScopedSaveState keep (g);
            g.reduceClipRegion (halfDisc (cx, cy, radius));
            const juce::Rectangle<float> upper (cx - radius, cy - radius, 2.0f * radius, radius);
            // the lamp behind the top of the disc, the glass darker toward its rim and the flat edge
            g.setGradientFill (juce::ColourGradient (pal.discLight.withAlpha (0.16f), cx, cy - radius * 0.55f, pal.discLight.withAlpha (0.0f),
                                                     cx, cy - radius * 0.55f - radius * 0.7f, true));
            g.fillRect (upper);
            g.setGradientFill (annulus ({ cx, cy }, radius * 0.55f, radius,
                                        { { 0.0f, black (0.0f) }, { 0.8f, black (0.06f) }, { 1.0f, black (0.32f) } }));
            g.fillRect (upper);
            g.setGradientFill (juce::ColourGradient (black (0.0f), cx, cy - 8.0f * s, black (0.35f), cx, cy, false));
            g.fillRect (juce::Rectangle<float> (cx - radius, cy - 8.0f * s, 2.0f * radius, 8.0f * s));
            // the cover glass: a broad faint reflection from the upper left, an elliptical glow that
            // fades to nothing at its own edge (cut by an ellipse it showed a step all round)
            const float ex = cx - radius * 0.35f, ey = cy - radius * 0.95f;
            // (drawn as a circle of radius 100 at the origin, then squashed, turned and placed)
            juce::FillType reflection (annulus ({ 0.0f, 0.0f }, 0.0f, 100.0f,
                                                { { 0.0f, white (0.09f) }, { 0.4f, white (0.065f) }, { 0.75f, white (0.022f) },
                                                  { 1.0f, white (0.0f) } }));
            reflection.transform = juce::AffineTransform::scale (radius * 0.75f / 100.0f, radius * 0.32f / 100.0f)
                                       .rotated (-0.35f).translated (ex, ey);
            g.setFillType (reflection);
            g.fillRect (upper);
        }
        // the hollow: set below the tiles, a dark lip round it
        g.setColour (black (0.75f));
        g.strokePath (arcPath (cx, cy, r0 + 0.3f * s, -kPi * 0.5f, kPi * 0.5f), juce::PathStrokeType (1.4f * s));
        g.setColour (pal.discLight.withAlpha (0.10f));
        g.strokePath (arcPath (cx, cy, r0 - 1.0f * s, -kPi * 0.42f, kPi * 0.42f), juce::PathStrokeType (0.5f * s));
    }

    // The note, inside the hollow: lit figures under the glass, as on the readouts.
    {
        const juce::Colour ink = model.hasNote ? (pal.lit ? pal.displayText : pal.text) : pal.dim;
        auto figure = [&] (const juce::String& figureText, float size, float centreY) {
            const auto& text = figureText;
            g.setFont (look.noteFont (size / s));
            const juce::Rectangle<float> area (cx - r0, centreY - size, 2.0f * r0, 2.0f * size);
            if (pal.lit && model.hasNote)
            {
                g.setColour (ink.withAlpha (0.05f));
                for (int k = 0; k < 8; ++k)
                {
                    const float a = static_cast<float> (k) * kPi * 0.25f, d = 2.4f * s;
                    g.drawText (text, area.translated (d * std::cos (a), d * std::sin (a)), juce::Justification::centred, false);
                }
                const float d = 0.8f * s;
                g.setColour (ink.withAlpha (0.18f));
                for (const auto off : { juce::Point<float> (-d, 0.0f), { d, 0.0f }, { 0.0f, -d }, { 0.0f, d } })
                    g.drawText (text, area.translated (off.x, off.y), juce::Justification::centred, false);
            }
            g.setColour (ink);
            g.drawText (text, area, juce::Justification::centred, false);
        };
        figure (model.hasNote ? model.note : juce::String (juce::CharPointer_UTF8 ("\xe2\x80\x94")), r0 * 0.72f, cy - r0 + r0 * 0.37f);
        figure (model.hasNote ? model.cents : juce::String ("No note"), r0 * 0.32f, cy - r0 + r0 * 0.80f);
    }

    paintScale (g, cx, cy, radius);
    paintIndicators (g, cx, cy, radius);

    // Below the flat edge, both under the disc: the reference from its left edge, the ring
    // numbers under their rings on the right.
    const float underY = cy + kUnderGap * s;
    g.setFont (look.labelFont (11.5f));
    g.setColour (pal.text);
    const double a4 = model.a4;
    const int dec = std::abs (a4 * 10.0 - std::round (a4 * 10.0)) > 1e-6 ? 2 : 1;
    g.drawText ("A4 = " + juce::String (a4, dec) + " Hz", juce::Rectangle<float> (cx - radius, underY - 8.0f * s, radius, 16.0f * s),
                juce::Justification::centredLeft, false);
    for (int k = 0; k < diapason::kStrobeBands; ++k)
    {
        const float x = cx + r0 + (static_cast<float> (k) + 0.5f) * ringW;
        g.drawText (juce::String (k + 1), juce::Rectangle<float> (x - 8.0f * s, underY - 8.0f * s, 16.0f * s, 16.0f * s),
                    juce::Justification::centred, false);
    }
}

void ArcView::paintRings (juce::Graphics& g, float cx, float cy, float r0, float ringW)
{
    const auto& pal = look.palette();
    const float s = look.scale();
    const auto& st = model.strobe;
    const bool moving = model.hasNote && st.active && !model.reduceMotion;
    // All notes turn at the same speed per cent: 100 % makes every note move as A4 would.
    const double scale = st.f_ref > 0.0 ? 440.0 * model.speed / st.f_ref : 0.0;
    std::vector<std::pair<juce::Path, float>> glows;

    for (int k = 0; k < diapason::kStrobeBands; ++k)
    {
        const int n = k + 1;
        const float ri = r0 + static_cast<float> (k) * ringW + 1.0f * s;
        const float ro = r0 + static_cast<float> (k + 1) * ringW - 1.0f * s;
        const auto box = juce::Rectangle<float> (cx - ro, cy - ro, 2.0f * ro, 2.0f * ro);
        const float inner = ri / ro;

        const auto& band = st.bands[static_cast<size_t> (k)];
        const float bright = model.hasNote && st.active ? brightness (band.phase_sd) : 0.0f;
        const auto lightColour = pal.discInk.interpolatedWith (pal.discLight, 0.13f + 0.87f * bright);

        // Ring n has 3n light and 3n dark segments over the half disc: a period of pi / (3n).
        const float period = kPi / (3.0f * static_cast<float> (n));
        double turn = 0.0;
        if (moving)
        {
            const double cycles = band.phase / (2.0 * juce::MathConstants<double>::pi) * scale;
            turn = (cycles - std::floor (cycles)) * period; // clockwise when sharp
        }
        float start = static_cast<float> (std::fmod (-turn, static_cast<double> (period)));
        if (start < 0.0f)
            start += period;

        if (pal.lit)
        {
            // Frosted tiles in rings, a dark seam round every tile; the lit ones carry the lamp,
            // brightest across their middle, the dark ones let a little of it through.
            const float da = 0.7f * s / ((ri + ro) * 0.5f) * 0.5f;
            juce::Path lit, dark;
            for (float a = start - period; a < kPi; a += period)
                for (int d = 0; d < 2; ++d)
                {
                    const float b0 = a + static_cast<float> (d) * period * 0.5f;
                    const float a1 = std::max (b0 + da, 0.0f), a2 = std::min (b0 + period * 0.5f - da, kPi);
                    if (a2 > a1)
                        (d == 0 ? lit : dark).addPieSegment (box, pieAngle (a2), pieAngle (a1), inner);
                }
            auto face = [&] (juce::Colour c, float edge) {
                return annulus ({ cx, cy }, ri, ro, { { 0.0f, c.darker (edge) }, { 0.45f, c }, { 1.0f, c.darker (edge * 1.3f) } });
            };
            g.setGradientFill (face (pal.discInk.interpolatedWith (pal.discLight, 0.10f + 0.04f * bright), 0.3f));
            g.fillPath (dark);
            g.setGradientFill (face (lightColour, 0.22f));
            g.fillPath (lit);
            glows.emplace_back (std::move (lit), bright);
            continue;
        }

        juce::Path ring;
        ring.addPieSegment (box, -kPi * 0.5f, kPi * 0.5f, inner);
        g.setColour (pal.discInk);
        g.fillPath (ring);
        juce::Path light;
        for (float a = start - period; a < kPi; a += period)
        {
            const float a1 = std::max (a, 0.0f);
            const float a2 = std::min (a + period * 0.5f, kPi);
            if (a2 > a1)
                light.addPieSegment (box, pieAngle (a2), pieAngle (a1), inner);
        }
        g.setColour (lightColour);
        g.fillPath (light);
    }

    if (glows.empty())
        return;
    // The backlight bleeding round every lit tile, over its seams and the dark tiles beside it:
    // drawn after all the rings so it spills across them, and a soft bloom over each tile.
    const float rOut = r0 + static_cast<float> (diapason::kStrobeBands) * ringW;
    const float pad = 10.0f * s;
    paintGlow (g, glows, juce::Rectangle<float> (cx - rOut - pad, cy - rOut - pad, 2.0f * (rOut + pad), rOut + 2.0f * pad));
    for (const auto& [lit, bright] : glows)
    {
        if (bright <= 0.0f)
            continue;
        g.setColour (pal.discLight.withAlpha (0.12f * bright));
        g.fillPath (lit);
    }
}

void ArcView::paintGlow (juce::Graphics& g, const std::vector<std::pair<juce::Path, float>>& glows, juce::Rectangle<float> region)
{
    // The glow falls off smoothly from each lit tile's edge. The tiles are drawn at half size into
    // a mask, each as bright as its ring, the mask is blurred (three box passes each way, close to
    // a Gaussian), and laid over in the lamp's colour. Inside the tiles it is mostly held back, so
    // it lights the seams and the dark tiles round them without washing out the lit faces.
    const float s = look.scale();
    constexpr int kDown = 2;
    const int w = std::max (1, juce::roundToInt (region.getWidth() / kDown));
    const int h = std::max (1, juce::roundToInt (region.getHeight() / kDown));
    if (glowMask.getWidth() != w || glowMask.getHeight() != h)
        glowMask = juce::Image (juce::Image::SingleChannel, w, h, true, juce::SoftwareImageType());
    else
        glowMask.clear (glowMask.getBounds());
    {
        juce::Graphics mg (glowMask);
        mg.addTransform (juce::AffineTransform::translation (-region.getX(), -region.getY())
                             .scaled (static_cast<float> (w) / region.getWidth(), static_cast<float> (h) / region.getHeight()));
        for (const auto& [lit, bright] : glows)
            if (bright > 0.0f)
            {
                mg.setColour (juce::Colours::white.withAlpha (bright));
                mg.fillPath (lit);
            }
    }

    const size_t n = static_cast<size_t> (w) * static_cast<size_t> (h);
    glowTiles.resize (n);
    glowBlur.resize (n);
    glowTmp.resize (n);
    {
        const juce::Image::BitmapData px (glowMask, juce::Image::BitmapData::readOnly);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
                glowTiles[static_cast<size_t> (y * w + x)] = static_cast<float> (*px.getPixelPointer (x, y)) / 255.0f;
    }
    glowBlur = glowTiles;

    // a running-sum box blur of the given radius along rows (step 1) or columns (step w)
    const int radius = std::max (1, juce::roundToInt (1.6f * s));
    auto pass = [&] (std::vector<float>& src, std::vector<float>& dst, int lines, int length, int lineStep, int step) {
        const float norm = 1.0f / static_cast<float> (2 * radius + 1);
        for (int l = 0; l < lines; ++l)
        {
            const int base = l * lineStep;
            auto at = [&] (int i) { return i < 0 || i >= length ? 0.0f : src[static_cast<size_t> (base + i * step)]; };
            float sum = 0.0f;
            for (int i = -radius; i <= radius; ++i)
                sum += at (i);
            for (int i = 0; i < length; ++i)
            {
                dst[static_cast<size_t> (base + i * step)] = sum * norm;
                sum += at (i + radius + 1) - at (i - radius);
            }
        }
    };
    for (int k = 0; k < 3; ++k)
    {
        pass (glowBlur, glowTmp, h, w, w, 1);
        pass (glowTmp, glowBlur, w, h, 1, w);
    }

    {
        const juce::Image::BitmapData px (glowMask, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
            {
                const size_t i = static_cast<size_t> (y * w + x);
                const float v = glowBlur[i] * (1.0f - 0.7f * glowTiles[i]);
                *px.getPixelPointer (x, y) = static_cast<juce::uint8> (juce::jlimit (0, 255, juce::roundToInt (v * 255.0f)));
            }
    }
    g.setColour (look.palette().discLight.withAlpha (0.75f));
    g.drawImage (glowMask, region, juce::RectanglePlacement::stretchToFit, true);
}

void ArcView::paintScale (juce::Graphics& g, float cx, float cy, float radius)
{
    const auto& pal = look.palette();
    const float s = look.scale();
    const ArcRadii rr (radius, s);
    static constexpr double ticks[] { -50, -20, -10, -5, -2, -1, 0, 1, 2, 5, 10, 20, 50 };
    static constexpr double labelled[] { -50, -10, -5, 0, 5, 10, 50 };
    auto isLabelled = [] (double c) { return std::find (std::begin (labelled), std::end (labelled), c) != std::end (labelled); };
    auto angle = [] (double deg) { return kPi * 0.5f - static_cast<float> (deg) * kScaleSpan * kPi / 180.0f; };
    // The scale is printed on the meter band: short ticks hanging from its outer edge, each
    // number under its own tick; dark ink on the lit face, light on smoked glass.
    const bool cream = pal.lit && meterFace != Preferences::MeterFace::glass; // a printed face, in either light
    const juce::Colour ink = cream ? juce::Colour (0xff2b1a08) : (pal.lit ? juce::Colour (0xffe9e2cf) : pal.text);
    g.setColour (ink);
    const float tickTop = rr.bandOut - 3.0f * s;
    for (const double c : ticks)
    {
        const float a = angle (needleDegrees (c));
        const float len = c == 0.0 ? 9.0f : (isLabelled (c) ? 7.0f : 4.5f);
        g.drawLine ({ polar (cx, cy, tickTop - len * s, a), polar (cx, cy, tickTop, a) }, std::max (1.0f, (c == 0.0 ? 1.6f : 1.1f) * s));
    }
    g.setFont (look.boldFont (11.5f));
    for (const double c : labelled)
    {
        const auto p = polar (cx, cy, rr.bandIn + 11.0f * s, angle (needleDegrees (c)));
        const juce::String t = c == 0.0 ? juce::String ("0")
                                        : (c > 0 ? "+" : juce::String (juce::CharPointer_UTF8 ("\xe2\x88\x92")))
                                              + juce::String (static_cast<int> (std::abs (c)));
        g.drawText (t, juce::Rectangle<float> (34.0f * s, 13.0f * s).withCentre (p), juce::Justification::centred, false);
    }

    if (!model.hasNote)
        return;
    // An edgewise meter's pointer: it moves over the band, just above the printed scale.
    const float a = angle (model.needleDeg);
    const auto p0 = polar (cx, cy, rr.bandIn + 1.5f * s, a), p1 = polar (cx, cy, rr.bandOut - 1.5f * s, a);
    if (!pal.lit)
    {
        g.setColour (pal.accent);
        g.drawLine ({ p0, p1 }, 2.2f * s);
        return;
    }
    if (!cream)
    {
        // behind smoked glass: thin painted metal, its shadow on the scale, a soft glow, a
        // lighter edge facing the light
        auto line = [&] (float w, juce::Colour c, float dx = 0.0f, float dy = 0.0f) {
            juce::Path p;
            p.startNewSubPath (p0.translated (dx, dy));
            p.lineTo (p1.translated (dx, dy));
            g.setColour (c);
            g.strokePath (p, juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        };
        line (2.4f * s, juce::Colours::black.withAlpha (0.5f), 1.4f * s, 1.8f * s);
        line (5.0f * s, pal.accent.withAlpha (0.22f));
        line (2.2f * s, pal.accent.darker (0.35f));
        line (1.2f * s, pal.accent.brighter (0.35f), -0.35f * s, -0.25f * s);
        return;
    }
    // Red painted sheet metal, as a real pointer: a straight shaft, its last third narrowing to a
    // sharp point at the scale; its shadow cast on the face, a lighter edge facing the light.
    const auto along = p1 - p0;
    const float length = along.getDistanceFromOrigin();
    if (length <= 0.0f)
        return;
    const juce::Point<float> across (-along.y / length, along.x / length), mid = p0 + along * 0.66f;
    auto blade = [&] (float halfWidth, float dx, float dy) {
        const juce::Point<float> d (dx, dy), w = across * halfWidth;
        juce::Path p;
        p.startNewSubPath (p0 + w + d);
        p.lineTo (mid + w + d);
        p.lineTo (p1 + d);
        p.lineTo (mid - w + d);
        p.lineTo (p0 - w + d);
        p.closeSubPath();
        return p;
    };
    const juce::Colour red (0xffc8281a);
    g.setColour (juce::Colour (static_cast<juce::uint8> (60), 25, 0, 0.35f));
    g.fillPath (blade (1.3f * s, 1.6f * s, 2.0f * s));
    g.setColour (red.darker (0.2f));
    g.fillPath (blade (1.15f * s, 0.0f, 0.0f));
    g.setColour (red.brighter (0.4f));
    g.fillPath (blade (0.4f * s, -0.4f * s, -0.3f * s));
}

void ArcView::paintIndicators (juce::Graphics& g, float cx, float cy, float /*radius*/)
{
    const auto& pal = look.palette();
    const float s = look.scale();
    // On the line below the arc, with A4 on the left and the ring numbers on the right: the
    // diamond in the middle and the arrows in the space either side of it.
    const float y = cy + kUnderGap * s;
    const float h = (pal.lit ? 15.0f : 14.0f) * kArrowScale * s, w = (pal.lit ? 12.0f : 11.0f) * kArrowScale * s;

    auto triangle = [&] (float x, bool left, bool on) {
        const std::vector<juce::Point<float>> pts = left ? std::vector<juce::Point<float>> { { x - w * 0.5f, y }, { x + w * 0.5f, y - h * 0.5f }, { x + w * 0.5f, y + h * 0.5f } }
                                                         : std::vector<juce::Point<float>> { { x + w * 0.5f, y }, { x - w * 0.5f, y - h * 0.5f }, { x - w * 0.5f, y + h * 0.5f } };
        if (pal.lit)
        {
            look.drawPilot (g, pts, on);
            return;
        }
        juce::Path p;
        p.addTriangle (pts[0], pts[1], pts[2]);
        g.setColour (on ? pal.accent : pal.unlit);
        g.fillPath (p);
    };

    const bool flat = model.hasNote && model.state == TuneState::flat;
    const bool sharp = model.hasNote && model.state == TuneState::sharp;
    // the arrows stand off the diamond by the same space whatever its size
    const float r = (pal.lit ? kDiamondLit : kDiamondFlat) * s;
    const float inner = r + (pal.lit ? 16.5f : 19.5f) * kArrowScale * s, outer = inner + 18.0f * kArrowScale * s;
    triangle (cx - outer, true, flat && model.far);
    triangle (cx - inner, true, flat);
    triangle (cx + inner, false, sharp);
    triangle (cx + outer, false, sharp && model.far);

    // The in-tune diamond: it brightens as the note comes near and is fully lit in tune (the
    // editor fades model.diamond); outlined when the reading is inside the tolerance but too
    // uncertain to call.
    const std::vector<juce::Point<float>> corners { { cx, y - r }, { cx + r, y }, { cx, y + r }, { cx - r, y } };
    juce::Path d;
    d.addQuadrilateral (corners[0].x, corners[0].y, corners[1].x, corners[1].y, corners[2].x, corners[2].y, corners[3].x, corners[3].y);
    const float level = juce::jlimit (0.0f, 1.0f, model.diamond);
    const bool unsure = model.hasNote && model.state == TuneState::uncertain;
    if (pal.lit)
    {
        // the lit pilot laid over the dark one, as transparent as the light is low
        look.drawPilot (g, corners, false);
        if (level > 0.004f)
        {
            g.beginTransparencyLayer (level);
            look.drawPilot (g, corners, true);
            g.endTransparencyLayer();
        }
        d = d.createPathWithRoundedCorners (1.6f * s);
    }
    else
    {
        g.setColour (pal.unlit.interpolatedWith (pal.accent, level));
        g.fillPath (d);
    }
    if (unsure)
    {
        g.setColour (pal.accent);
        g.strokePath (d, juce::PathStrokeType (1.6f * s));
    }
}

// ---------------------------------------------------------------------------------------- lamps

void StatusView::paint (juce::Graphics& g)
{
    const auto& pal = look.palette();
    const float s = look.scale();
    // DROP in the corner: the jewel level with the top row of keys in the other corner, the name
    // under it, and as much panel to the left of the two as there is above the jewel
    constexpr float kKeysMiddle = 22.0f + 16.0f;            // the keys' top row: 22 in, 32 high
    const float unit = s * 1.2f * 6.0f / 11.0f;             // the jewel's drawing unit: a 7.2 lens
    const float half = 11.0f * unit * 1.3f;                 // to the corners of its nut
    const auto font = look.legendFont();
    const float nameW = juce::GlyphArrangement::getStringWidth (font, "DROP");
    const float blockW = std::max (nameW, 2.0f * half);
    const float above = kKeysMiddle * s - half;
    const juce::Point<float> c (above + blockW * 0.5f, kKeysMiddle * s);
    const auto red = Palette::discColour (Preferences::DiscLight::red);
    if (pal.lit)
        look.drawJewelLamp (g, c, unit, red, dropped);
    else
        look.drawLamp (g, c, 6.0f * s, dropped, red);
    g.setFont (font);
    g.setColour (pal.text);
    g.drawText ("DROP", juce::Rectangle<float> (blockW + 20.0f * s, 18.0f * s).withCentre ({ c.x, c.y + half + 7.0f * s - PanelLook::capitalsLift (font) }),
                juce::Justification::centred, false);
}

// ------------------------------------------------------------------------------------- partials

void PartialsView::paint (juce::Graphics& g)
{
    const auto& pal = look.palette();
    const float s = look.scale();
    auto area = getLocalBounds().toFloat().reduced (PanelLook::kGroupInset * s, 0.0f).withTrimmedTop (12.0f * s)
                    .withTrimmedBottom (8.0f * s);
    look.drawGroup (g, area, "PARTIALS");
    auto inner = area.reduced (PanelLook::kContentInset * s, PanelLook::kGroupPadding * s).withTrimmedTop (7.0f * s);
    if (pal.lit)
        look.drawDisplayWindow (g, inner);
    inner = inner.reduced (14.0f * s, 6.0f * s);

    const float rowH = inner.getHeight() / static_cast<float> (diapason::kStrobeBands);
    g.setFont (look.numberFont (15.5f));
    const juce::Colour ink = pal.lit ? pal.displayText : pal.text;
    const float w = inner.getWidth();
    for (int k = 0; k < diapason::kStrobeBands; ++k)
    {
        const auto& r = rows[static_cast<size_t> (k)];
        const auto line = juce::Rectangle<float> (inner.getX(), inner.getY() + rowH * static_cast<float> (k), w, rowH);
        const auto c = ink.withAlpha (r.has ? 0.28f + 0.72f * r.bright : 0.28f);
        look.drawDisplayText (g, juce::String (k + 1), line.withWidth (w * 0.08f), juce::Justification::centredLeft, c);
        if (!r.has)
            continue;
        look.drawDisplayText (g, r.cents, line.withX (line.getX() + w * 0.08f).withWidth (w * 0.30f),
                              juce::Justification::centredRight, c);
        look.drawDisplayText (g, r.sd, line.withX (line.getX() + w * 0.40f).withWidth (w * 0.30f),
                              juce::Justification::centredRight, c);
        look.drawDisplayText (g, r.level, line.withX (line.getX() + w * 0.72f).withWidth (w * 0.28f),
                              juce::Justification::centredRight, c);
    }
}

// ---------------------------------------------------------------------------------- measurement

void MeasurementView::paint (juce::Graphics& g)
{
    const auto& pal = look.palette();
    const float s = look.scale();
    auto area = getLocalBounds().toFloat().reduced (PanelLook::kGroupInset * s, 0.0f).withTrimmedTop (12.0f * s);
    const auto top = area.removeFromTop (188.0f * s);
    look.drawGroup (g, top, "MEASUREMENT");
    // each window sits 6 + 2 inside its cell: the cells start that much short of the content inset
    const auto cellsArea = top.reduced ((PanelLook::kContentInset - 8.0f) * s, 12.0f * s).withTrimmedTop (2.0f * s);
    const float cw = cellsArea.getWidth() * 0.5f, ch = cellsArea.getHeight() / 3.0f;
    for (int k = 0; k < static_cast<int> (cells.size()); ++k)
    {
        const auto cell = juce::Rectangle<float> (cellsArea.getX() + cw * static_cast<float> (k % 2),
                                                  cellsArea.getY() + ch * static_cast<float> (k / 2), cw, ch)
                              .reduced (6.0f * s, 2.0f * s);
        const auto box = cell.withTrimmedTop (22.0f * s).reduced (2.0f * s, 1.0f * s);
        // a readout's legend stands alone over its window, without brackets
        look.drawLegend (g, box.getX(), box.getWidth(), cell.getY() + 9.0f * s, cells[static_cast<size_t> (k)].label, false);
        if (pal.lit)
            look.drawDisplayWindow (g, box);
        g.setFont (look.numberFont (15.0f));
        look.drawDisplayText (g, cells[static_cast<size_t> (k)].value, box.reduced (6.0f * s, 0.0f).translated (0.0f, 0.5f * s),
                              juce::Justification::centred, pal.lit ? pal.displayText : pal.text);
    }
}

// ---------------------------------------------------------------------------------- symbol keys

void SymbolKey::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    look.drawButtonBackground (g, *this, {}, highlighted, down);
    const auto area = look.keyLegendArea (getLocalBounds().toFloat(), down);
    const float d = std::min (area.getWidth(), area.getHeight());
    const float x = area.getCentreX(), y = area.getCentreY();
    g.setColour (look.keyInk (getToggleState()));
    switch (symbol)
    {
        case Symbol::partials:
        {
            // a spectrum: bars falling off from the fundamental, on a base line
            const float bw = 0.10f * d, step = 0.17f * d, base = y + 0.30f * d, x0 = x - 2.0f * step;
            const float heights[] { 0.62f, 0.46f, 0.34f, 0.24f, 0.16f };
            for (int k = 0; k < 5; ++k)
                g.fillRect (juce::Rectangle<float> (x0 + static_cast<float> (k) * step - bw * 0.5f, base - heights[k] * d, bw, heights[k] * d));
            g.fillRect (juce::Rectangle<float> (x0 - bw, base, 4.0f * step + 2.0f * bw, std::max (1.0f, 0.06f * d)));
            break;
        }
        case Symbol::measurement:
        {
            // a readout: a window with figures in it
            const float w = 0.74f * d, h = 0.44f * d;
            g.drawRect (juce::Rectangle<float> (w, h).withCentre ({ x, y }), 0.08f * d);
            for (int k = 0; k < 4; ++k)
                g.fillRect (juce::Rectangle<float> (x - w * 0.5f + w * (0.16f + 0.19f * static_cast<float> (k)), y - 0.2f * h, 0.1f * w, 0.4f * h));
            break;
        }
        case Symbol::settings:
        {
            // three faders
            const float hh = 0.32f * d, knob[] { 0.35f, -0.45f, 0.1f };
            for (int k = 0; k < 3; ++k)
            {
                const float fx = x + static_cast<float> (k - 1) * 0.22f * d;
                g.drawLine (fx, y - hh, fx, y + hh, 0.06f * d);
                g.fillRect (juce::Rectangle<float> (0.16f * d, 0.11f * d).withCentre ({ fx, y + knob[k] * hh }));
            }
            break;
        }
    }
}

// ------------------------------------------------------------------------------- colour buttons

void ColourLampButton::paintButton (juce::Graphics& g, bool highlighted, bool)
{
    const float s = look.scale();
    const auto c = getLocalBounds().toFloat().getCentre();
    const bool chosen = getToggleState();
    if (look.palette().lit)
    {
        look.drawJewelLamp (g, c, s, colour, chosen, highlighted);
        if (hasKeyboardFocus (false))
            look.drawFocusOutline (g, juce::Rectangle<float> (30.0f * s, 30.0f * s).withCentre (c));
        return;
    }
    const float r = 8.0f * s;
    look.drawLamp (g, c, r, true, highlighted ? colour.brighter (0.2f) : colour);
    if (chosen)
    {
        g.setColour (look.palette().frame);
        g.drawEllipse (juce::Rectangle<float> (2.0f * r + 9.0f * s, 2.0f * r + 9.0f * s).withCentre (c), 1.4f * s);
    }
    if (hasKeyboardFocus (false))
        look.drawFocusOutline (g, juce::Rectangle<float> (2.0f * r + 12.0f * s, 2.0f * r + 12.0f * s).withCentre (c));
}
