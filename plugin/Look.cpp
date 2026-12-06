// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Look.h"

#include <BinaryData.h>

PanelLook::PanelLook()
{
    using namespace DiapasonFonts;
    medium = juce::Typeface::createSystemTypefaceFor (BarlowSemiCondensedMedium_ttf, BarlowSemiCondensedMedium_ttfSize);
    semibold = juce::Typeface::createSystemTypefaceFor (BarlowSemiCondensedSemiBold_ttf, BarlowSemiCondensedSemiBold_ttfSize);
    mono = juce::Typeface::createSystemTypefaceFor (B612MonoRegular_ttf, B612MonoRegular_ttfSize);
}

juce::Typeface::Ptr PanelLook::getTypefaceForFont (const juce::Font& f)
{
    // anything drawn with the default sans (tooltips, text editors) uses the panel lettering too
    if (f.getTypefaceName() == juce::Font::getDefaultSansSerifFontName())
        return f.isBold() ? semibold : medium;
    return LookAndFeel_V4::getTypefaceForFont (f);
}

juce::Colour Palette::discColour (Preferences::DiscLight light)
{
    switch (light)
    {
        case Preferences::DiscLight::amber:   return juce::Colour (0xfff2a33a);
        case Preferences::DiscLight::green:   return juce::Colour (0xff5cff8a);
        case Preferences::DiscLight::iceBlue: return juce::Colour (0xff8fd8ff);
        case Preferences::DiscLight::red:     return juce::Colour (0xffff4a3d);
        case Preferences::DiscLight::warmWhite:
        default:                              return juce::Colour (0xfffff4d8);
    }
}

Palette Palette::make (Preferences::Theme theme, Preferences::DiscLight light)
{
    Palette p;
    p.theme = theme;
    p.lit = theme == Preferences::Theme::lit;
    switch (theme)
    {
        case Preferences::Theme::dark:
            p.background = juce::Colour (0xff000000);
            p.text = juce::Colour (0xffe6e6e6);
            p.dim = juce::Colour (0xff8a8a8a);
            p.accent = juce::Colour (0xfff2a33a);
            p.unlit = juce::Colour (0xff3a3a3a);
            p.frame = juce::Colour (0xff5a5a5a);
            p.displayBg = juce::Colour (0xff000000);
            p.displayText = juce::Colour (0xffe6e6e6);
            p.discLight = discColour (light);
            p.discInk = juce::Colour (0xff0c0c0c);
            p.discWindow = juce::Colour (0xff000000);
            p.buttonFace = juce::Colour (0xff000000);
            p.buttonText = juce::Colour (0xffe6e6e6);
            p.buttonOnText = juce::Colour (0xff000000);
            break;
        case Preferences::Theme::light:
            p.background = juce::Colour (0xfff3f1ec);
            p.text = juce::Colour (0xff1d1d1f);
            p.dim = juce::Colour (0xff6e6c68);
            p.accent = juce::Colour (0xffc4610a);
            p.unlit = juce::Colour (0xffcfcdc8);
            p.frame = juce::Colour (0xff9c9a95);
            p.displayBg = juce::Colour (0xfff3f1ec);
            p.displayText = juce::Colour (0xff1d1d1f);
            // On paper the strobe is printed: dark segments on the page colour.
            p.discLight = juce::Colour (0xff1d1d1f);
            p.discInk = juce::Colour (0xffe4e2dc);
            p.discWindow = juce::Colour (0xfff3f1ec);
            p.buttonFace = juce::Colour (0xfff3f1ec);
            p.buttonText = juce::Colour (0xff1d1d1f);
            p.buttonOnText = juce::Colour (0xffffffff);
            break;
        case Preferences::Theme::lit:
        default:
            p.background = juce::Colour (0xff121110); // black vinyl
            p.text = juce::Colour (0xfff0efe9);
            p.dim = juce::Colour (0xffa6a49e);
            p.accent = juce::Colour (0xfff2a33a);
            p.unlit = juce::Colour (0xff5e4a2a);
            p.frame = juce::Colour (0xffd9d7d0);
            p.displayBg = juce::Colour (0xff17130e);
            p.displayText = juce::Colour (0xfff2a33a);
            p.discLight = discColour (light);
            p.discInk = juce::Colour (0xff141210);
            p.discWindow = juce::Colour (0xff0b0a09);
            p.buttonFace = juce::Colour (0xff5d5d5a);
            p.buttonText = juce::Colour (0xffe8e6df);
            p.buttonOnText = juce::Colour (0xff221a0e);
            break;
    }
    return p;
}

void PanelLook::setPalette (const Palette& p, float scale)
{
    pal = p;
    s = scale;
    setColour (juce::ResizableWindow::backgroundColourId, pal.background);
    setColour (juce::Label::textColourId, pal.text);
    setColour (juce::Slider::textBoxTextColourId, pal.displayText);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxHighlightColourId, pal.accent.withAlpha (0.4f));
    setColour (juce::TextEditor::textColourId, pal.displayText);
    setColour (juce::TextEditor::backgroundColourId, pal.displayBg);
    setColour (juce::TextEditor::highlightColourId, pal.accent.withAlpha (0.4f));
    setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
    setColour (juce::TextEditor::focusedOutlineColourId, pal.accent);
    setColour (juce::CaretComponent::caretColourId, pal.displayText);
    setColour (juce::TooltipWindow::backgroundColourId, pal.lit ? juce::Colour (0xff2a2a28) : pal.background);
    setColour (juce::TooltipWindow::textColourId, pal.text);
    setColour (juce::TooltipWindow::outlineColourId, pal.frame);
    setColour (juce::ComboBox::textColourId, pal.displayText);
    setColour (juce::PopupMenu::backgroundColourId, pal.lit ? juce::Colour (0xff2a2a28) : pal.background);
    setColour (juce::PopupMenu::textColourId, pal.text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, pal.accent.withAlpha (pal.lit ? 0.35f : 0.25f));
    setColour (juce::PopupMenu::highlightedTextColourId, pal.text);
}

void PanelLook::drawComboBox (juce::Graphics& g, int width, int height, bool, int, int, int, int, juce::ComboBox& box)
{
    // a display window that names the choice, with a small mark that says it opens a list
    const auto window = juce::Rectangle<float> (static_cast<float> (width), static_cast<float> (height)).reduced (2.0f * s);
    drawDisplayWindow (g, window);
    const float h = 4.0f * s, cx = window.getRight() - 10.0f * s, cy = window.getCentreY();
    juce::Path mark;
    mark.addTriangle (cx - h, cy - h * 0.5f, cx + h, cy - h * 0.5f, cx, cy + h * 0.6f);
    g.setColour ((pal.lit ? pal.displayText : pal.text).withAlpha (box.isEnabled() ? 0.8f : 0.3f));
    g.fillPath (mark);
    if (box.hasKeyboardFocus (false))
        drawFocusOutline (g, window);
}

juce::Font PanelLook::getComboBoxFont (juce::ComboBox&)
{
    return labelFont (13.0f);
}

void PanelLook::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    const auto b = box.getLocalBounds().reduced (static_cast<int> (std::round (6.0f * s)), 0)
                       .withTrimmedRight (static_cast<int> (std::round (14.0f * s)));
    label.setBounds (b);
    label.setFont (getComboBoxFont (box));
    label.setJustificationType (juce::Justification::centred);
}

juce::Font PanelLook::getPopupMenuFont()
{
    return labelFont (13.0f);
}

namespace
{
constexpr float kPi = juce::MathConstants<float>::pi;

// The same pseudo-random numbers on every run, so the textures never change.
struct Lcg
{
    juce::uint32 seed;
    float next()
    {
        seed = (seed * 1103515245u + 12345u) & 0x7fffffffu;
        return static_cast<float> (seed) / static_cast<float> (0x7fffffff);
    }
};

juce::Colour rgba (int r, int g, int b, float a)
{
    return juce::Colour (static_cast<juce::uint8> (r), static_cast<juce::uint8> (g), static_cast<juce::uint8> (b), a);
}

// A gradient with any number of stops.
juce::ColourGradient gradient (juce::Point<float> from, juce::Point<float> to, bool radial,
                               std::initializer_list<std::pair<float, juce::Colour>> stops)
{
    juce::ColourGradient gr;
    gr.point1 = from;
    gr.point2 = to;
    gr.isRadial = radial;
    for (const auto& [t, c] : stops)
        gr.addColour (t, c);
    return gr;
}

juce::Path roundRect (juce::Rectangle<float> r, float radius)
{
    juce::Path p;
    p.addRoundedRectangle (r, std::min ({ radius, r.getWidth() * 0.5f, r.getHeight() * 0.5f }));
    return p;
}

void hLine (juce::Graphics& g, float x0, float x1, float y, float width)
{
    g.drawLine (x0, y, x1, y, width);
}

// JUCE centres a line of text by its box, ascent to descent, and Barlow's capitals sit low in that
// box: centred that way a legend reads two pixels low on its key. This is how far up to move the
// text so the middle of the capitals falls where the box's middle was.
float liftOfCapitals (const juce::Font& f)
{
    juce::GlyphArrangement ga;
    ga.addLineOfText (f, "H", 0.0f, 0.0f);
    juce::Path p;
    ga.createPath (p);
    const float capHeight = -p.getBounds().getY();
    return (f.getAscent() - f.getDescent() - capHeight) * 0.5f;
}
} // namespace

// The design boards size Barlow by its em; a JUCE font height is larger than its em (measured on
// the renders: the em is 0.84 of the height).
juce::Font PanelLook::panelFont (bool bold, float px, float spacing) const
{
    const float h = px * s / 0.84f;
    return juce::Font (juce::FontOptions (bold ? semibold : medium).withHeight (h)).withExtraKerningFactor (spacing * s / h);
}

juce::Font PanelLook::legendFont() const
{
    return panelFont (true, 10.5f * 1.12f, 0.12f * 10.5f);
}

float PanelLook::capitalsLift (const juce::Font& f)
{
    return liftOfCapitals (f);
}

// Barlow and Share Tech Mono run smaller than the system sans at the same height: the sizes the
// views ask for were chosen with that sans, so these scale them up to the same visual size.
juce::Font PanelLook::labelFont (float size) const
{
    return juce::Font (juce::FontOptions (medium).withHeight (size * 1.12f * s)).withExtraKerningFactor (0.04f);
}

juce::Font PanelLook::boldFont (float size) const
{
    return juce::Font (juce::FontOptions (semibold).withHeight (size * 1.12f * s)).withExtraKerningFactor (0.05f);
}

juce::Font PanelLook::numberFont (float size) const
{
    return juce::Font (juce::FontOptions (mono).withHeight (size * 1.0f * s));
}

juce::Font PanelLook::noteFont (float size) const
{
    return juce::Font (juce::FontOptions (semibold).withHeight (size * s));
}

namespace
{
// Figures on a display. In the fixed-width figures every character takes a whole cell, and a
// decimal comma leaves a gap that reads as a space ("293, 66477"): the figures after a comma move
// left by half a cell, as the point's narrow shape lets it pass for a narrow one.
void drawFigures (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> area, juce::Justification just)
{
    if (!text.containsAnyOf (",."))
    {
        g.drawText (text, area, just, false);
        return;
    }
    juce::GlyphArrangement ga;
    ga.addLineOfText (g.getCurrentFont(), text, 0.0f, 0.0f);
    const int n = ga.getNumGlyphs();
    // The decimal sign in a cell of half width: its ink centred in the first half of its cell,
    // what follows it half a cell to the left. By the ink, because the font does not centre the
    // point in its cell.
    for (int i = 0; i < n; ++i)
        if (const auto c = ga.getGlyph (i).getCharacter(); c == ',' || c == '.')
        {
            const auto cellBox = ga.getGlyph (i).getBounds();
            const float cell = cellBox.getWidth();
            juce::Path ink;
            ga.getGlyph (i).createPath (ink);
            const float centre = ink.isEmpty() ? cellBox.getCentreX() : ink.getBounds().getCentreX();
            ga.moveRangeOfGlyphs (i, 1, cellBox.getX() + 0.25f * cell - centre, 0.0f);
            if (i + 1 < n)
                ga.moveRangeOfGlyphs (i + 1, n - i - 1, -0.5f * cell, 0.0f);
        }
    ga.justifyGlyphs (0, n, area.getX(), area.getY(), area.getWidth(), area.getHeight(), just);
    ga.draw (g);
}
} // namespace

void PanelLook::drawDisplayText (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> area,
                                 juce::Justification just, juce::Colour colour) const
{
    if (pal.lit && colour.getAlpha() > 0)
    {
        // lit figures under smoked glass: a soft halo, a fine bleed into the glass, then the figure
        g.setColour (colour.withMultipliedAlpha (0.045f));
        for (int k = 0; k < 8; ++k)
        {
            const float a = static_cast<float> (k) * kPi * 0.25f, d = 2.0f * s;
            drawFigures (g, text, area.translated (d * std::cos (a), d * std::sin (a)), just);
        }
        const float d = 0.8f * s;
        g.setColour (colour.withMultipliedAlpha (0.18f));
        for (const auto off : { juce::Point<float> (-d, 0.0f), { d, 0.0f }, { 0.0f, -d }, { 0.0f, d } })
            drawFigures (g, text, area.translated (off.x, off.y), just);
    }
    g.setColour (colour);
    drawFigures (g, text, area, just);
}

void PanelLook::drawPanelTexture (juce::Graphics& g, juce::Rectangle<int> b) const
{
    if (!pal.lit || b.isEmpty())
        return;
    if (texture.getWidth() != b.getWidth() || texture.getHeight() != b.getHeight() || textureScale != s)
    {
        // Black vinyl with a fine crinkle: a height field (value noise at three scales, and thin
        // ridges where a fourth crosses its middle) lit from the upper left, so the grain has
        // relief. The same every time (fixed seed); made once per size.
        const int w = b.getWidth(), h = b.getHeight();
        Lcg rnd { 0x5eed };
        struct Noise
        {
            float cell = 1.0f;
            int gw = 0;
            std::vector<float> v;
            float at (float x, float y) const
            {
                const float fx = x / cell, fy = y / cell;
                const int ix = static_cast<int> (fx), iy = static_cast<int> (fy);
                float tx = fx - static_cast<float> (ix), ty = fy - static_cast<float> (iy);
                tx = tx * tx * (3.0f - 2.0f * tx);
                ty = ty * ty * (3.0f - 2.0f * ty);
                const float* r0 = &v[static_cast<size_t> (iy * gw + ix)];
                const float* r1 = r0 + gw;
                return (r0[0] * (1.0f - tx) + r0[1] * tx) * (1.0f - ty) + (r1[0] * (1.0f - tx) + r1[1] * tx) * ty;
            }
        };
        auto grid = [&] (float cell) {
            Noise n;
            n.cell = std::max (0.5f, cell);
            n.gw = static_cast<int> (std::ceil (static_cast<float> (w) / n.cell)) + 2;
            const int gh = static_cast<int> (std::ceil (static_cast<float> (h) / n.cell)) + 2;
            n.v.resize (static_cast<size_t> (n.gw * gh));
            for (auto& x : n.v)
                x = rnd.next();
            return n;
        };
        const auto fine = grid (2.2f * s), mid = grid (6.0f * s), wide = grid (30.0f * s), vein = grid (5.0f * s);
        std::vector<float> height (static_cast<size_t> (w * h));
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
            {
                const float fx = static_cast<float> (x), fy = static_cast<float> (y);
                const float ridge = 1.0f - std::abs (2.0f * vein.at (fx, fy) - 1.0f);
                const float r2 = ridge * ridge;
                height[static_cast<size_t> (y * w + x)] = 0.45f * fine.at (fx, fy) + 0.3f * mid.at (fx, fy)
                                                        + 0.1f * wide.at (fx, fy) + 0.1f * r2 * r2 * r2;
            }
        texture = juce::Image (juce::Image::ARGB, w, h, true);
        juce::Image::BitmapData px (texture, juce::Image::BitmapData::writeOnly);
        const int k = std::max (1, juce::roundToInt (s));
        auto hAt = [&] (int x, int y) { return height[static_cast<size_t> (y * w + x)]; };
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
            {
                const int x0 = std::max (0, x - k), y0 = std::max (0, y - k);
                const int x1 = std::min (w - 1, x + k), y1 = std::min (h - 1, y + k);
                const float relief = (hAt (x0, y0) - hAt (x1, y1)) * 2.2f; // the slope toward the light
                const float v = relief + 0.25f * (hAt (x, y) - 0.6f);
                px.setPixelColour (x, y, v > 0.0f ? rgba (255, 246, 230, std::min (1.0f, v * 0.09f))
                                                  : rgba (0, 0, 0, std::min (1.0f, -v * 0.14f)));
            }
        textureScale = s;
    }
    g.drawImageAt (texture, b.getX(), b.getY());
}

void PanelLook::drawGroove (juce::Graphics& g, const juce::Path& p) const
{
    const juce::PathStrokeType::JointStyle joint = juce::PathStrokeType::curved;
    g.setColour (juce::Colours::white.withAlpha (0.24f));
    g.strokePath (p, juce::PathStrokeType (1.4f * s, joint), juce::AffineTransform::translation (1.3f * s, 1.3f * s));
    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.strokePath (p, juce::PathStrokeType (1.8f * s, joint));
}

juce::String PanelLook::capitals (const juce::String& text)
{
    // JUCE's toUpperCase goes through the C library, which on Windows leaves accented letters as
    // they are ("PéRDIDA"). Latin-1 and Latin Extended-A, the scripts the panel's fonts carry, by hand.
    juce::String out;
    out.preallocateBytes (text.getNumBytesAsUTF8() + 8);
    for (auto p = text.getCharPointer(); !p.isEmpty();)
    {
        auto c = p.getAndAdvance();
        if (c >= 'a' && c <= 'z')
            c -= 32;
        else if (c >= 0xe0 && c <= 0xfe && c != 0xf7)
            c -= 32;
        else if (c == 0xff)
            c = 0x178;
        else if (c >= 0x100 && c <= 0x17f && c != 0x131 && c != 0x138 && c != 0x149 && c != 0x17f)
        {
            // pairs, capital first, except from Ĺ to Ň and from Ź to Ž, where the capital is odd
            const bool oddCapitals = (c >= 0x139 && c <= 0x148) || (c >= 0x179 && c <= 0x17e);
            if (oddCapitals ? (c % 2 == 0) : (c % 2 == 1))
                c -= 1;
        }
        out += juce::String::charToString (c);
    }
    return out;
}

void PanelLook::drawGroup (juce::Graphics& g, juce::Rectangle<float> area, const juce::String& name) const
{
    const auto title = capitals (name);
    const float x0 = area.getX(), x1 = area.getRight(), y0 = area.getY(), y1 = area.getBottom();
    const float cx = area.getCentreX();
    if (pal.lit)
    {
        // engraved in the panel, its corners rounded; the title in the gap at the top
        const auto font = panelFont (true, 12.0f * 1.12f, 0.05f * 12.0f);
        const float tw = juce::GlyphArrangement::getStringWidth (font, title) + 12.0f * s, r = 3.0f * s;
        juce::Path p;
        p.startNewSubPath (cx - tw * 0.5f, y0);
        p.lineTo (x0 + r, y0);
        p.quadraticTo (x0, y0, x0, y0 + r);
        p.lineTo (x0, y1 - r);
        p.quadraticTo (x0, y1, x0 + r, y1);
        p.lineTo (x1 - r, y1);
        p.quadraticTo (x1, y1, x1, y1 - r);
        p.lineTo (x1, y0 + r);
        p.quadraticTo (x1, y0, x1 - r, y0);
        p.lineTo (cx + tw * 0.5f, y0);
        drawGroove (g, p);
        g.setColour (pal.text);
        g.setFont (font);
        g.drawText (title, juce::Rectangle<float> (cx - tw * 0.5f, y0 - 9.0f * s - capitalsLift (font), tw, 18.0f * s),
                    juce::Justification::centred, false);
        return;
    }
    const auto font = boldFont (12.0f);
    const float titleW = juce::GlyphArrangement::getStringWidth (font, title) + 12.0f * s;
    const float line = std::max (1.0f, s);
    g.setColour (pal.frame.withAlpha (0.7f));
    g.drawLine (x0, y0, cx - titleW * 0.5f, y0, line);
    g.drawLine (cx + titleW * 0.5f, y0, x1, y0, line);
    g.drawLine (x0, y0, x0, y1, line);
    g.drawLine (x1, y0, x1, y1, line);
    g.drawLine (x0, y1, x1, y1, line);
    g.setColour (pal.text);
    g.setFont (font);
    g.drawText (title, juce::Rectangle<float> (cx - titleW * 0.5f, y0 - 9.0f * s - capitalsLift (font), titleW, 18.0f * s),
                juce::Justification::centred, false);
}

void PanelLook::drawLegend (juce::Graphics& g, float x, float w, float y, const juce::String& name, bool brackets) const
{
    const auto text = capitals (name);
    const auto font = legendFont();
    const float tw = juce::GlyphArrangement::getStringWidth (font, text), cx = x + w * 0.5f, gap = 5.0f * s;
    g.setFont (font);
    g.setColour (pal.text);
    g.drawText (text, juce::Rectangle<float> (cx - tw * 0.5f - 4.0f * s, y - 8.0f * s - capitalsLift (font), tw + 8.0f * s, 16.0f * s),
                juce::Justification::centred, false);
    if (brackets && w > tw + 4.0f * gap)
    {
        juce::Path p;
        p.startNewSubPath (cx - tw * 0.5f - gap, y);
        p.lineTo (x, y);
        p.lineTo (x, y + 4.0f * s);
        p.startNewSubPath (cx + tw * 0.5f + gap, y);
        p.lineTo (x + w, y);
        p.lineTo (x + w, y + 4.0f * s);
        g.setColour (pal.text.withAlpha (0.55f));
        g.strokePath (p, juce::PathStrokeType (1.0f * s));
    }
}

const juce::Image& PanelLook::smokeTile() const
{
    if (smoke.isNull())
    {
        // Smoked glass is not even: a soft warm cloud, a few random cells blended smoothly. The
        // blend wraps round the tile's edges, so repeated tiles meet without a seam.
        constexpr int n = 16, size = 192, cell = size / n;
        struct Premul
        {
            float r, g, b, a;
        };
        std::array<Premul, n * n> cells;
        Lcg rnd { 0x5a0c };
        for (auto& c : cells)
        {
            const float v = rnd.next() * 2.0f - 1.0f;
            const float a = v > 0.0f ? 0.06f * v : -0.14f * v;
            c = v > 0.0f ? Premul { 150.0f * a, 100.0f * a, 45.0f * a, a } : Premul { 0.0f, 0.0f, 0.0f, a };
        }
        auto at = [&] (int i, int j) -> const Premul& { return cells[static_cast<size_t> (((j + n) % n) * n + (i + n) % n)]; };
        smoke = juce::Image (juce::Image::ARGB, size, size, true);
        juce::Image::BitmapData px (smoke, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < size; ++y)
            for (int x = 0; x < size; ++x)
            {
                const float fx = (static_cast<float> (x) + 0.5f) / cell - 0.5f, fy = (static_cast<float> (y) + 0.5f) / cell - 0.5f;
                const int i = static_cast<int> (std::floor (fx)), j = static_cast<int> (std::floor (fy));
                float tx = fx - static_cast<float> (i), ty = fy - static_cast<float> (j);
                tx = tx * tx * (3.0f - 2.0f * tx);
                ty = ty * ty * (3.0f - 2.0f * ty);
                const auto& c00 = at (i, j);
                const auto& c10 = at (i + 1, j);
                const auto& c01 = at (i, j + 1);
                const auto& c11 = at (i + 1, j + 1);
                auto mix = [&] (float Premul::*f) {
                    return (c00.*f * (1.0f - tx) + c10.*f * tx) * (1.0f - ty) + (c01.*f * (1.0f - tx) + c11.*f * tx) * ty;
                };
                const float a = mix (&Premul::a);
                const float k = a > 0.0f ? 1.0f / a : 0.0f;
                px.setPixelColour (x, y, rgba (juce::roundToInt (mix (&Premul::r) * k), juce::roundToInt (mix (&Premul::g) * k),
                                               juce::roundToInt (mix (&Premul::b) * k), a));
            }
    }
    return smoke;
}

const juce::Image& PanelLook::grainTile() const
{
    if (grain.isNull())
    {
        // random specks, lighter and darker: the texture of frosted plastic
        const int n = 64;
        grain = juce::Image (juce::Image::ARGB, n, n, true);
        juce::Graphics tg (grain);
        Lcg rnd { 0x9a11 };
        for (int i = 0; i < n * n / 2; ++i)
        {
            const float v = rnd.next();
            const auto c = v > 0.5f ? juce::Colours::white.withAlpha (0.10f + 0.12f * rnd.next())
                                    : juce::Colours::black.withAlpha (0.08f + 0.12f * rnd.next());
            const int x = std::min (n - 1, static_cast<int> (rnd.next() * n));
            const int y = std::min (n - 1, static_cast<int> (rnd.next() * n));
            tg.setColour (c);
            tg.fillRect (x, y, 1, 1);
        }
    }
    return grain;
}

void PanelLook::drawDisplayWindow (juce::Graphics& g, juce::Rectangle<float> a) const
{
    if (!pal.lit)
    {
        g.setColour (pal.frame);
        g.drawRect (a, std::max (1.0f, s));
        return;
    }
    // Warm smoked glass in a thin raised metal frame. Light from above: the frame's top edge is
    // bright, its sides fall off, its lower edge catches light again; the glass is shaded under the
    // frame's upper lip, darker toward its edges, clouded, and warm behind the readings.
    const float r = 3.0f * s, fw = 1.8f * s;
    const auto f = a.expanded (fw);
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillRoundedRectangle (f.translated (0.0f, 1.2f * s), r + fw);
    g.setGradientFill (gradient ({ 0.0f, f.getY() }, { 0.0f, f.getBottom() }, false,
                                 { { 0.0f, juce::Colour (0xffd8d7d1) }, { 0.3f, juce::Colour (0xff8d8c87) },
                                   { 0.75f, juce::Colour (0xff5c5b57) }, { 1.0f, juce::Colour (0xffa9a8a2) } }));
    g.fillRoundedRectangle (f, r + fw * 0.6f);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawRoundedRectangle (f, r + fw * 0.6f, 0.5f * s);
    g.setColour (juce::Colours::white.withAlpha (0.6f));
    hLine (g, f.getX() + r, f.getRight() - r, f.getY() + 0.5f * s, 0.6f * s);
    g.setColour (juce::Colours::white.withAlpha (0.3f));
    hLine (g, f.getX() + r, f.getRight() - r, f.getBottom() - 0.45f * s, 0.5f * s);
    g.setColour (juce::Colour (0xff0a0806)); // the seam
    g.fillRoundedRectangle (a.expanded (0.7f * s), r);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff261c11), 0.0f, a.getY(), juce::Colour (0xff140e08), 0.0f,
                                             a.getBottom(), false));
    g.fillRoundedRectangle (a, r);
    {
        juce::Graphics::ScopedSaveState keep (g);
        g.reduceClipRegion (roundRect (a, r));
        g.setTiledImageFill (smokeTile(), 0, 0, 1.0f);
        g.fillRect (a);
        // warm light behind the readings: an ellipse the shape of the window
        const float vr = a.getHeight() * 0.7f;
        juce::FillType vignette (gradient ({ 0.0f, 0.0f }, { vr, 0.0f }, true,
                                           { { 0.0f, rgba (140, 80, 20, 0.22f) }, { 0.6f, rgba (110, 60, 15, 0.08f) },
                                             { 1.0f, rgba (0, 0, 0, 0.35f) } }));
        vignette.transform = juce::AffineTransform::scale (a.getWidth() / a.getHeight(), 1.0f)
                                 .translated (a.getCentreX(), a.getCentreY());
        g.setFillType (vignette);
        g.fillRect (a);
        // shade under the lip; a faint sheen on the glass from the upper left
        g.setGradientFill (juce::ColourGradient (rgba (0, 0, 0, 0.6f), 0.0f, a.getY(), rgba (0, 0, 0, 0.0f), 0.0f,
                                                 a.getY() + 4.0f * s, false));
        g.fillRect (a);
        g.setGradientFill (juce::ColourGradient (rgba (255, 240, 216, 0.07f), a.getX(), a.getY(), rgba (255, 240, 216, 0.0f),
                                                 a.getX() + a.getWidth() * 0.35f, a.getBottom(), false));
        g.fillRect (a);
    }
    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.drawRoundedRectangle (a, r, 0.6f * s);
}

void PanelLook::drawLamp (juce::Graphics& g, juce::Point<float> c, float radius, bool on, juce::Colour colour) const
{
    const auto lens = juce::Rectangle<float> (radius * 2.0f, radius * 2.0f).withCentre (c);
    g.setColour (on ? colour : pal.unlit);
    g.fillEllipse (lens);
}

void PanelLook::drawJewelLamp (juce::Graphics& g, juce::Point<float> c, float u, juce::Colour colour, bool on,
                               bool highlighted) const
{
    // A faceted jewel lamp. A steel hex nut, only its corners showing around a thick turned bezel;
    // inside, a cut-glass lens: a table in the middle, a ring of kites and a scalloped crown, deep
    // colour when unlit. Light from the upper left: one facet shows a bright reflection, the edge
    // darkens against the bezel and the light through the glass brightens its lower side. Lit, the
    // lamp fills it with saturated light and fine rays.
    const float r = 11.0f * u, light = -0.75f;
    auto at = [c] (float rr, float a) { return c.translated (rr * std::sin (a), -rr * std::cos (a)); };
    auto facing = [light] (float a) { return 0.5f + 0.5f * std::cos (a - light); };
    auto circle = [c] (float rr) { return juce::Rectangle<float> (2.0f * rr, 2.0f * rr).withCentre (c); };
    auto white = [] (float a) { return juce::Colours::white.withAlpha (a); };
    auto black = [] (float a) { return juce::Colours::black.withAlpha (a); };

    if (on)
    {
        g.setGradientFill (juce::ColourGradient (colour.withAlpha (0.55f), c.x, c.y, colour.withAlpha (0.0f), c.x + 2.0f * r, c.y, true));
        g.fillEllipse (circle (2.0f * r));
    }

    // the nut: flats just outside the bezel, so only its corners show
    const float b1 = r + 2.6f * u, nutR = (b1 + 0.9f * u) / std::cos (kPi / 6.0f);
    auto hex = [&] (float rr) {
        juce::Path p;
        for (int k = 0; k < 6; ++k)
        {
            const auto q = at (rr, kPi / 6.0f + static_cast<float> (k) * kPi / 3.0f);
            k == 0 ? p.startNewSubPath (q) : p.lineTo (q);
        }
        p.closeSubPath();
        return p;
    };
    g.setColour (black (0.55f));
    g.fillPath (hex (nutR), juce::AffineTransform::translation (0.8f * u, 1.8f * u));
    const juce::Colour steel (0xff84827c);
    for (int k = 0; k < 6; ++k)
    {
        const float a0 = kPi / 6.0f + static_cast<float> (k) * kPi / 3.0f, am = a0 + kPi / 6.0f, f = facing (am);
        juce::Path p;
        p.addTriangle (at (nutR, a0), at (nutR, a0 + kPi / 3.0f), c);
        g.setColour (f > 0.5f ? steel.brighter ((f - 0.5f) * 1.6f) : steel.darker ((0.5f - f) * 1.4f));
        g.fillPath (p);
    }
    g.setColour (black (0.6f));
    g.strokePath (hex (nutR), juce::PathStrokeType (0.7f * u));

    // the bezel: a thick turned ring lit from the upper left, turning marks, the inner step lit the other way
    g.setColour (black (0.5f));
    g.fillEllipse (circle (b1 + 0.6f * u));
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffdedcd5), c.x - b1 * 0.6f, c.y - b1 * 0.8f, juce::Colour (0xff55534f),
                                             c.x + b1 * 0.6f, c.y + b1 * 0.8f, false));
    g.fillEllipse (circle (b1));
    g.setColour (white (0.18f));
    for (const float k : { 0.3f, 0.55f, 0.8f })
        g.drawEllipse (circle (r + k * (b1 - r)), 0.4f * u);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3c3b38), c.x, c.y - r, juce::Colour (0xffb9b7b0), c.x, c.y + r, false));
    g.fillEllipse (circle (r + 0.9f * u));

    // the glass: the light's hue, saturated as coloured glass is (a pale warm white stays pale)
    const float sat0 = colour.getSaturation();
    auto deep = juce::Colour::fromHSV (colour.getHue(), sat0 < 0.3f ? 0.28f : 1.0f,
                                       on ? 1.0f : (sat0 < 0.3f ? 0.66f : 0.62f), 1.0f);
    if (highlighted && !on)
        deep = deep.brighter (0.2f);
    {
        juce::Graphics::ScopedSaveState keep (g);
        juce::Path lensPath;
        lensPath.addEllipse (circle (r));
        g.reduceClipRegion (lensPath);
        g.setColour (deep.darker (0.25f));
        g.fillRect (circle (r));
        constexpr int n = 9;
        const float step = 2.0f * kPi / n, table = r * 0.36f, mid = r * 0.7f;
        auto tone = [&] (float a, float lift) {
            const float f = facing (a);
            return f > 0.5f ? deep.brighter ((f - 0.5f) * (on ? 0.9f : 1.2f) + lift) : deep.darker ((0.5f - f) * (on ? 0.3f : 1.6f));
        };
        const auto seam = on ? rgba (150, 70, 0, 0.35f) : black (0.45f);
        for (int k = 0; k < n; ++k)
        {
            const float a0 = static_cast<float> (k) * step + 0.2f, a1 = a0 + step, am = a0 + step * 0.5f;
            juce::Path crown; // the crown scallop: it carries the light through the glass, bright at the bottom
            crown.startNewSubPath (at (mid, a0));
            crown.quadraticTo (at (r * 1.2f, am), at (mid, a1));
            crown.lineTo (at (r * 1.3f, a1));
            crown.lineTo (at (r * 1.3f, a0));
            crown.closeSubPath();
            const float low = 0.5f - 0.5f * std::cos (am);
            g.setColour (low > 0.5f ? deep.brighter ((low - 0.5f) * (on ? 1.0f : 1.4f)) : deep.darker ((0.5f - low) * (on ? 0.6f : 1.8f)));
            g.fillPath (crown);
            if (low > 0.6f)
            {
                juce::Path crescent;
                crescent.startNewSubPath (at (mid * 1.03f, a0 + step * 0.15f));
                crescent.quadraticTo (at (r * 1.17f, am), at (mid * 1.03f, a1 - step * 0.15f));
                g.setColour (white ((low - 0.6f) * (on ? 1.2f : 1.5f)));
                g.strokePath (crescent, juce::PathStrokeType (0.6f * u));
            }
            juce::Path kite; // between two table corners, pointing out
            kite.startNewSubPath (at (table, a0));
            kite.lineTo (at (mid, a0));
            kite.quadraticTo (at (r * 0.98f, am), at (mid, a1));
            kite.lineTo (at (table, a1));
            kite.closeSubPath();
            g.setColour (tone (am, on ? 0.2f : 0.05f));
            g.fillPath (kite);
            juce::Path small; // a small facet splitting the kite, facing the other way
            small.addTriangle (at (table, a0), at (mid * 0.92f, am), at (table, a1));
            g.setColour (tone (am + kPi * 0.8f, on ? 0.35f : 0.1f));
            g.fillPath (small);
            juce::Path seams;
            seams.startNewSubPath (at (table, a0));
            seams.lineTo (at (mid, a0));
            seams.quadraticTo (at (r * 1.2f, am), at (mid, a1));
            seams.startNewSubPath (at (table, a0));
            seams.lineTo (at (mid * 0.92f, am));
            seams.lineTo (at (table, a1));
            g.setColour (seam);
            g.strokePath (seams, juce::PathStrokeType (0.55f * u));
        }
        juce::Path top;
        for (int k = 0; k < n; ++k)
        {
            const auto q = at (table, static_cast<float> (k) * step + 0.2f);
            k == 0 ? top.startNewSubPath (q) : top.lineTo (q);
        }
        top.closeSubPath();
        g.setColour (on ? deep.brighter (0.6f) : tone (-0.4f, 0.15f));
        g.fillPath (top);
        g.setColour (seam);
        g.strokePath (top, juce::PathStrokeType (0.55f * u));

        // light through the glass: the lower side glows; the edge darkens against the bezel
        g.setGradientFill (juce::ColourGradient (deep.brighter (on ? 0.8f : 1.0f).withAlpha (on ? 0.45f : 0.55f), c.x, c.y + r * 0.75f,
                                                 deep.withAlpha (0.0f), c.x, c.y + r * 0.75f - r * 0.9f, true));
        g.fillRect (circle (r));
        g.setGradientFill (juce::ColourGradient (black (0.0f), c.x, c.y, black (on ? 0.25f : 0.4f), c.x + r, c.y, true));
        g.fillRect (circle (r));
        // the table: fine rays and a centre point, there unlit too; hot when lit
        if (on)
        {
            g.setGradientFill (juce::ColourGradient (rgba (255, 244, 192, 0.9f), c.x, c.y, rgba (255, 208, 96, 0.0f),
                                                     c.x + table * 1.4f, c.y, true));
            g.fillEllipse (circle (table * 1.4f));
        }
        juce::Path rays;
        for (int k = 0; k < 18; ++k)
        {
            rays.startNewSubPath (c);
            rays.lineTo (at (table * 0.98f, static_cast<float> (k) * kPi / 9.0f));
        }
        g.setColour (on ? rgba (255, 250, 225, 0.5f) : deep.brighter (0.9f).withAlpha (0.3f));
        g.strokePath (rays, juce::PathStrokeType (0.35f * u));
        g.setColour (on ? rgba (255, 255, 240, 0.95f) : deep.brighter (1.2f).withAlpha (0.6f));
        g.fillEllipse (circle (0.7f * u));

        // The reflection of the room, each part filling a facet of the cut exactly: the half kites
        // either side of the seam nearest the light (the near one bright, the far one fainter), the
        // small facet beside them, the crown above, and the seam itself a crisp white edge.
        const float ak = std::round ((light - 0.2f) / step) * step + 0.2f;
        auto qp = [&] (float a0, float t) { // a point on a kite's outer curve, t from 0 at a0 to 1 at a0 + step
            const auto p0 = at (mid, a0), p1 = at (r * 0.98f, a0 + step * 0.5f), p2 = at (mid, a0 + step);
            const float v = 1.0f - t;
            return p0 * (v * v) + p1 * (2.0f * v * t) + p2 * (t * t);
        };
        auto halfKite = [&] (float a0, bool near) {
            juce::Path p;
            const float am = a0 + step * 0.5f;
            p.startNewSubPath (at (table, near ? a0 + step : a0));
            p.lineTo (at (mid * 0.92f, am));
            for (int i = 0; i <= 8; ++i)
                p.lineTo (qp (a0, near ? 0.5f + static_cast<float> (i) / 16.0f : 0.5f - static_cast<float> (i) / 16.0f));
            p.closeSubPath();
            return p;
        };
        g.setColour (white (on ? 0.6f : 0.82f));
        g.fillPath (halfKite (ak - step, true));
        g.setColour (white (on ? 0.25f : 0.38f));
        g.fillPath (halfKite (ak, false));
        juce::Path facet;
        facet.addTriangle (at (table, ak - step), at (mid * 0.92f, ak - step * 0.5f), at (table, ak));
        g.setColour (white (on ? 0.18f : 0.25f));
        g.fillPath (facet);
        juce::Path crown;
        crown.startNewSubPath (at (mid, ak - step));
        crown.quadraticTo (at (r * 1.2f, ak - step * 0.5f), at (mid, ak));
        crown.lineTo (at (r * 1.3f, ak));
        crown.lineTo (at (r * 1.3f, ak - step));
        crown.closeSubPath();
        g.setColour (white (on ? 0.15f : 0.22f));
        g.fillPath (crown);
        g.setColour (white (0.9f));
        g.drawLine ({ at (table, ak), at (mid, ak) }, 0.5f * u);
    }
    // a thin dark ring where the glass meets the bezel, and the bezel's bright inner lip at the bottom
    g.setColour (black (0.7f));
    g.drawEllipse (circle (r), 0.8f * u);
    juce::Path lip;
    lip.addCentredArc (c.x, c.y, r + 0.7f * u, r + 0.7f * u, 0.0f, kPi * 0.5f + 0.25f, kPi * 1.5f - 0.25f, true);
    g.setColour (white (0.55f));
    g.strokePath (lip, juce::PathStrokeType (0.5f * u));
}

void PanelLook::drawPilot (juce::Graphics& g, const std::vector<juce::Point<float>>& pts, bool on) const
{
    // A cut-glass pilot in any outline, the same family as the round jewels: a bezel of the arc's
    // turned metal, and inside it a table and a facet on each side split by a small star facet,
    // light from the upper left. Lit, the lamp fills it and the table burns.
    const int n = static_cast<int> (pts.size());
    if (n < 3)
        return;
    juce::Point<float> c;
    float top = pts[0].y, bottom = pts[0].y, left = pts[0].x, right = pts[0].x;
    for (const auto& p : pts)
    {
        c += p;
        top = std::min (top, p.y);
        bottom = std::max (bottom, p.y);
        left = std::min (left, p.x);
        right = std::max (right, p.x);
    }
    c /= static_cast<float> (n);
    const float size = right - left;
    const auto colour = pal.accent;
    const auto deep = juce::Colour::fromHSV (colour.getHue(), 1.0f, on ? 1.0f : 0.42f, 1.0f);
    const float fw = 2.0f * s;
    juce::Path poly;
    poly.startNewSubPath (pts[0]);
    for (int k = 1; k < n; ++k)
        poly.lineTo (pts[static_cast<size_t> (k)]);
    poly.closeSubPath();
    const auto shape = poly.createPathWithRoundedCorners (1.6f * s);
    auto stroke = [] (float w) { return juce::PathStrokeType (w, juce::PathStrokeType::curved); };
    auto black = [] (float a) { return juce::Colours::black.withAlpha (a); };

    if (on)
    {
        // light thrown onto the panel, spreading along the line of pilots: flattened so it fades out
        // within the room under the arc
        const float rx = size * 1.5f, ry = std::min (rx, 15.0f * s);
        juce::FillType halo (juce::ColourGradient (colour.withAlpha (0.32f), 0.0f, 0.0f, colour.withAlpha (0.0f), rx, 0.0f, true));
        halo.transform = juce::AffineTransform::scale (1.0f, ry / rx).translated (c.x, c.y);
        g.setFillType (halo);
        g.fillEllipse (juce::Rectangle<float> (2.0f * rx, 2.0f * ry).withCentre (c));
    }
    // the bezel: its shadow on the panel, a black outline, the metal, a bright lip on the side
    // facing the light, and the dark seam where the glass sits in it
    const auto shadow = juce::AffineTransform::translation (0.8f * s, 2.0f * s);
    g.setColour (black (0.4f));
    g.strokePath (shape, stroke (2.0f * fw + 1.6f * s), shadow);
    g.fillPath (shape, shadow);
    const float half = size * 0.5f + fw;
    const auto metal = gradient ({ c.x - half, top - fw }, { c.x + half * 0.6f, bottom + fw }, false,
                                 { { 0.0f, juce::Colour (0xfff4f3ee) }, { 0.45f, juce::Colour (0xffbdbcb5) }, { 1.0f, juce::Colour (0xff6f6e69) } });
    g.setColour (black (0.6f));
    g.strokePath (shape, stroke (2.0f * fw + 1.0f * s));
    g.setGradientFill (metal);
    g.strokePath (shape, stroke (2.0f * fw));
    {
        juce::Graphics::ScopedSaveState keep (g);
        juce::Path lit; // the half facing the light: above the line through the centre across the light
        lit.startNewSubPath (c.x - size * 2.0f, c.y + size * 1.5f);
        lit.lineTo (c.x + size * 2.0f, c.y - size * 1.5f);
        lit.lineTo (c.x + size * 2.0f, c.y - size * 3.0f);
        lit.lineTo (c.x - size * 2.0f, c.y - size * 3.0f);
        lit.closeSubPath();
        g.reduceClipRegion (lit);
        g.setColour (juce::Colours::white.withAlpha (0.65f));
        g.strokePath (shape, stroke (2.0f * fw - 0.1f * s));
        g.setGradientFill (metal);
        g.strokePath (shape, stroke (2.0f * fw - 1.4f * s));
    }
    g.setColour (juce::Colour (0xff060505));
    g.strokePath (shape, stroke (1.6f * s));

    // the glass
    {
        juce::Graphics::ScopedSaveState keep (g);
        g.reduceClipRegion (shape);
        g.setColour (deep.darker (0.25f));
        g.fillRect (juce::Rectangle<float> (c.x - size * 2.0f, top - size, size * 4.0f, size * 3.0f));
        std::vector<juce::Point<float>> t, mid;
        for (int k = 0; k < n; ++k)
        {
            const auto& p = pts[static_cast<size_t> (k)];
            const auto& q = pts[static_cast<size_t> ((k + 1) % n)];
            t.push_back (c + (p - c) * 0.42f);
            mid.push_back ((p + q) * 0.5f);
        }
        const juce::Point<float> toLight (-0.6f, -0.8f);
        struct Piece
        {
            float lit;
            juce::Path left, right;
        };
        std::vector<Piece> pieces;
        auto tri = [] (juce::Point<float> a, juce::Point<float> b, juce::Point<float> d) {
            juce::Path p;
            p.addTriangle (a, b, d);
            return p;
        };
        for (int k = 0; k < n; ++k)
        {
            const auto& p = pts[static_cast<size_t> (k)];
            const auto& q = pts[static_cast<size_t> ((k + 1) % n)];
            const auto m = mid[static_cast<size_t> (k)], tp = t[static_cast<size_t> (k)], tq = t[static_cast<size_t> ((k + 1) % n)];
            float nx = q.y - p.y, ny = -(q.x - p.x);
            const float nl = std::hypot (nx, ny);
            nx /= nl;
            ny /= nl;
            if (nx * (m.x - c.x) + ny * (m.y - c.y) < 0.0f) // outward
            {
                nx = -nx;
                ny = -ny;
            }
            const float lit = nx * toLight.x + ny * toLight.y, low = ny; // facing the light; facing down
            auto tone = [&] (float v) { return v > 0.0f ? deep.brighter (v * (on ? 0.8f : 0.6f)) : deep.darker (-v * (on ? 0.5f : 1.6f)); };
            Piece piece { lit, tri (p, m, tp), tri (m, q, tq) };
            g.setColour (tone (0.55f * lit + 0.35f * low));
            g.fillPath (piece.left);
            g.fillPath (piece.right);
            g.setColour (tone (-0.4f * lit + 0.2f * low + 0.1f));
            g.fillPath (tri (m, tp, tq));
            pieces.push_back (std::move (piece));
        }
        juce::Path table;
        table.startNewSubPath (t[0]);
        for (int k = 1; k < n; ++k)
            table.lineTo (t[static_cast<size_t> (k)]);
        table.closeSubPath();
        g.setColour (on ? deep.brighter (0.6f) : deep);
        g.fillPath (table);
        juce::Path seams;
        for (int k = 0; k < n; ++k)
        {
            const auto i = static_cast<size_t> (k), j = static_cast<size_t> ((k + 1) % n);
            seams.startNewSubPath (pts[i]);
            seams.lineTo (t[i]);
            seams.startNewSubPath (mid[i]);
            seams.lineTo (t[i]);
            seams.startNewSubPath (mid[i]);
            seams.lineTo (t[j]);
        }
        seams.addPath (table);
        g.setColour (on ? rgba (150, 70, 0, 0.4f) : black (0.5f));
        g.strokePath (seams, juce::PathStrokeType (0.4f * s));
        if (on)
        {
            g.setGradientFill (juce::ColourGradient (rgba (255, 244, 192, 0.85f), c.x, c.y, rgba (255, 208, 96, 0.0f),
                                                     c.x + size * 0.45f, c.y, true));
            g.fillEllipse (juce::Rectangle<float> (size * 0.9f, size * 0.9f).withCentre (c));
        }
        // the reflection: the piece of the facet that faces the light most
        const auto best = std::max_element (pieces.begin(), pieces.end(), [] (const Piece& a, const Piece& b) { return a.lit < b.lit; });
        g.setColour (juce::Colours::white.withAlpha (on ? 0.55f : 0.75f));
        g.fillPath (best->left);
        g.setColour (juce::Colours::white.withAlpha (on ? 0.2f : 0.3f));
        g.fillPath (best->right);
        g.setColour (black (0.45f)); // the edge of the glass darker against the bezel
        g.strokePath (shape, stroke (1.4f * s));
    }
    g.setColour (black (0.7f));
    g.strokePath (shape, stroke (0.6f * s));
}

void PanelLook::drawCornerResizer (juce::Graphics& g, int w, int h, bool isMouseOver, bool isMouseDragging)
{
    const bool active = isMouseOver || isMouseDragging;
    const float fw = static_cast<float> (w), fh = static_cast<float> (h);
    if (pal.lit)
    {
        // the bottom right screw of drawPanelDecoration sits 10 from both edges, 5 in radius
        if (active)
        {
            const juce::Point<float> c (fw - 10.0f * s, fh - 10.0f * s);
            g.setColour (juce::Colours::white.withAlpha (isMouseDragging ? 0.35f : 0.22f));
            g.drawEllipse (juce::Rectangle<float> (13.0f * s, 13.0f * s).withCentre (c), 1.0f * s);
        }
        return;
    }
    // two short strokes across the corner, in the panel's dim ink
    g.setColour (pal.dim.withAlpha (active ? 0.9f : 0.5f));
    const float u = std::min (fw, fh), m = 3.0f * s;
    for (const float d : { 0.45f, 0.75f })
        g.drawLine (fw - m, fh - m - u * d, fw - m - u * d, fh - m, 1.0f * s);
}

void PanelLook::drawPanelDecoration (juce::Graphics& g, juce::Rectangle<float> b) const
{
    if (!pal.lit)
        return;
    g.setColour (juce::Colours::white.withAlpha (0.10f));
    g.drawLine (b.getX(), b.getY() + 0.5f, b.getRight(), b.getY() + 0.5f, std::max (1.0f, s));
    g.drawLine (b.getX() + 0.5f, b.getY(), b.getX() + 0.5f, b.getBottom(), std::max (1.0f, s));
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.drawLine (b.getX(), b.getBottom() - 0.5f, b.getRight(), b.getBottom() - 0.5f, std::max (1.0f, s));
    g.drawLine (b.getRight() - 0.5f, b.getY(), b.getRight() - 0.5f, b.getBottom(), std::max (1.0f, s));

    // slotted screw heads in shallow counterbores, lit from the upper left, each slot at its own angle
    const float r = 5.0f * s, m = 10.0f * s;
    const juce::Point<float> corners[] { { b.getX() + m, b.getY() + m }, { b.getRight() - m, b.getY() + m },
                                         { b.getX() + m, b.getBottom() - m }, { b.getRight() - m, b.getBottom() - m } };
    int k = 0;
    for (const auto c : corners)
    {
        const float angle = 0.5f + 0.7f * static_cast<float> (k++);
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillEllipse (juce::Rectangle<float> (2.0f * (r + 0.9f * s), 2.0f * (r + 0.9f * s)).withCentre (c.translated (0.4f * s, 0.9f * s)));
        const auto head = juce::Rectangle<float> (2.0f * r, 2.0f * r).withCentre (c);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffe4e3de), c.x - r * 0.45f, c.y - r * 0.5f, juce::Colour (0xff55554f),
                                                 c.x + r * 0.9f, c.y + r * 0.9f, true));
        g.fillEllipse (head);
        g.setColour (rgba (30, 30, 28, 0.9f));
        g.drawEllipse (head, 0.6f * s);
        juce::Path rim;
        rim.addCentredArc (c.x, c.y, r - 0.6f * s, r - 0.6f * s, 0.0f, kPi * 1.55f, kPi * 2.1f, true);
        g.setColour (juce::Colours::white.withAlpha (0.5f));
        g.strokePath (rim, juce::PathStrokeType (0.5f * s));
        const juce::Point<float> d (std::cos (angle) * r * 0.82f, std::sin (angle) * r * 0.82f);
        const juce::Point<float> nrm (-std::sin (angle), std::cos (angle));
        const float side = nrm.y > 0.0f ? 1.0f : -1.0f; // the slot's wall that faces up catches the light
        g.setColour (juce::Colour (0xff1c1c1a));
        g.drawLine ({ c - d, c + d }, 1.5f * s);
        const auto o = nrm * (side * 0.85f * s);
        g.setColour (juce::Colours::white.withAlpha (0.45f));
        g.drawLine ({ c - d + o, c + d + o }, 0.45f * s);
    }
}

// Shown only when the keyboard has moved the focus (buttons do not take it on a click). In Lit
// it is a soft amber glow round the control, not a drawn box.
void PanelLook::drawFocusOutline (juce::Graphics& g, juce::Rectangle<float> area) const
{
    if (pal.lit)
    {
        g.setColour (pal.accent.withAlpha (0.25f));
        g.drawRoundedRectangle (area.expanded (4.0f * s), 5.0f * s, 4.0f * s);
        g.setColour (pal.accent.withAlpha (0.7f));
        g.drawRoundedRectangle (area.expanded (3.0f * s), 4.5f * s, 1.2f * s);
        return;
    }
    g.setColour (pal.accent);
    g.drawRect (area.expanded (2.0f * s), std::max (1.5f, 1.5f * s));
}

void PanelLook::drawKey (juce::Graphics& g, juce::Rectangle<float> bounds, bool on, bool highlighted, bool down) const
{
    // A lit square key: a narrow black plastic frame flat on the panel and, set back inside it, the
    // cap. Light comes from the upper left: the frame's lip shades the top of the cap, the bottom of
    // the cap's rim catches the light, its sides glint, and the frosted face is lightest in the
    // middle and darker toward its edges. Unlit the cap is yellowish ivory; lit, amber. Held down,
    // the cap sinks in its frame.
    const auto b = bounds.reduced (2.0f * s);
    const auto rest = keyFace (b, false);
    const auto face = keyFace (b, down);
    const auto frame = rest.expanded (2.6f * s);
    const float kf = 2.0f * s, kr = 1.2f * s;
    auto white = [] (float a) { return juce::Colours::white.withAlpha (a); };
    auto black = [] (float a) { return juce::Colours::black.withAlpha (a); };

    if (on)
    {
        // lit, the cap's light spills a little onto the panel round the frame: a soft glow the
        // shape of the key, fading to nothing by the edge of the button (painting stops there, so
        // it must reach zero inside it), in half-pixel rings
        const float margin = juce::jmin (frame.getX() - bounds.getX(), frame.getY() - bounds.getY(),
                                         bounds.getRight() - frame.getRight(), bounds.getBottom() - frame.getBottom());
        const float step = 0.5f;
        for (float d = step * 0.5f; d < margin; d += step)
        {
            const float t = 1.0f - d / margin;
            g.setColour (pal.accent.withAlpha (0.38f * t * t));
            g.drawRoundedRectangle (frame.expanded (d), kf + d, step);
        }
    }

    // the frame: a hairline shadow under it, black plastic, a highlight along its top edge
    g.setColour (black (0.45f));
    g.fillRoundedRectangle (frame.translated (0.0f, 0.7f * s), kf);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2b2a28), 0.0f, frame.getY(), juce::Colour (0xff121211), 0.0f,
                                             frame.getBottom(), false));
    g.fillRoundedRectangle (frame, kf);
    g.setColour (white (0.22f));
    hLine (g, frame.getX() + kf, frame.getRight() - kf, frame.getY() + 0.5f * s, 0.7f * s);
    g.setColour (black (0.85f));
    g.drawRoundedRectangle (frame, kf, 0.6f * s);
    const auto opening = rest.expanded (0.9f * s);
    g.setColour (juce::Colour (0xff070706));
    g.fillRoundedRectangle (opening, kr + 0.6f * s);
    if (on) // light from the cap on the inside of the frame
    {
        g.setGradientFill (juce::ColourGradient (pal.accent.withAlpha (0.3f), face.getCentreX(), face.getCentreY(),
                                                 pal.accent.withAlpha (0.0f), face.getX() + face.getWidth() * 1.1f, face.getCentreY(), true));
        g.fillRoundedRectangle (frame, kf);
    }

    // the cap's rim: shaded at the top by the frame, lit at the bottom
    g.setGradientFill (on ? juce::ColourGradient (juce::Colour (0xff9c5206), 0.0f, face.getY(), juce::Colour (0xffffdc94), 0.0f, face.getBottom(), false)
                          : juce::ColourGradient (juce::Colour (0xff5a5242), 0.0f, face.getY(), juce::Colour (0xffeee2bf), 0.0f, face.getBottom(), false));
    g.fillRoundedRectangle (face, kr);
    {
        // light from the upper left: the rim's left side lighter, its right side darker, and the gap
        // under the frame's lip at the top
        juce::Graphics::ScopedSaveState keep (g);
        g.reduceClipRegion (roundRect (face, kr));
        g.setGradientFill (juce::ColourGradient (white (on ? 0.18f : 0.22f), face.getX(), 0.0f, black (0.0f),
                                                 face.getX() + face.getWidth() * 0.3f, 0.0f, false));
        g.fillRect (face);
        g.setGradientFill (juce::ColourGradient (black (0.0f), face.getX() + face.getWidth() * 0.7f, 0.0f, black (on ? 0.2f : 0.3f),
                                                 face.getRight(), 0.0f, false));
        g.fillRect (face);
        g.setGradientFill (juce::ColourGradient (black (0.6f), 0.0f, face.getY(), black (0.0f), 0.0f, face.getY() + 0.9f * s, false));
        g.fillRect (face.withHeight (0.9f * s));
    }
    g.setColour (on ? rgba (255, 226, 160, 0.55f) : rgba (255, 248, 225, 0.4f));
    hLine (g, face.getX() + kr, face.getRight() - kr, face.getY() + 1.1f * s, 0.45f * s);
    if (on) // the lit cap shows on the frame's lower inner wall
    {
        g.setColour (rgba (255, 170, 60, 0.55f));
        hLine (g, opening.getX() + kr, opening.getRight() - kr, opening.getBottom() - 0.35f * s, 0.7f * s);
    }

    // the frosted face inside the rim
    const auto top = face.reduced (2.0f * s);
    const float kt = kr * 0.7f;
    auto fill = on ? juce::Colour (0xfffbbb52) : juce::Colour (0xffd4c39a); // warm amber lit, warm ivory dark
    if (down)
        fill = fill.darker (0.06f);
    else if (highlighted && !on)
        fill = fill.brighter (0.08f);
    g.setColour (fill);
    g.fillRoundedRectangle (top, kt);
    {
        juce::Graphics::ScopedSaveState keep (g);
        g.reduceClipRegion (roundRect (top, kt));
        // vignette: an ellipse the shape of the face, light in the middle, darker toward the edges
        const float vr = top.getHeight() * 0.75f;
        juce::FillType vignette (on ? gradient ({ 0.0f, 0.0f }, { vr, 0.0f }, true,
                                                { { 0.0f, rgba (255, 250, 232, 1.0f) }, { 0.55f, rgba (255, 208, 118, 0.5f) },
                                                  { 1.0f, rgba (170, 80, 0, 0.45f) } })
                                    : gradient ({ 0.0f, 0.0f }, { vr, 0.0f }, true,
                                                { { 0.0f, rgba (255, 248, 222, 0.35f) }, { 0.6f, rgba (255, 240, 200, 0.0f) },
                                                  { 1.0f, rgba (80, 55, 10, 0.32f) } }));
        vignette.transform = juce::AffineTransform::scale (top.getWidth() / top.getHeight(), 1.0f)
                                 .translated (top.getCentreX(), top.getY() + top.getHeight() * 0.55f);
        g.setFillType (vignette);
        g.fillRect (top);
        // frosted plastic: a fine stipple over the whole face
        g.setTiledImageFill (grainTile(), 0, 0, on ? 0.3f : 0.45f);
        g.fillRect (top);
    }
    // the shade of the frame's lip across the top of the face
    g.setGradientFill (juce::ColourGradient (on ? rgba (138, 64, 0, 0.22f) : rgba (58, 42, 8, 0.16f), 0.0f, top.getY(), black (0.0f),
                                             0.0f, top.getY() + top.getHeight() * 0.25f, false));
    g.fillRoundedRectangle (top, kt);
    // the face sits a step below the rim: a dark seam round it, and a light bevel inside along the
    // top and left that faces the light
    g.setColour (on ? rgba (130, 60, 0, 0.6f) : rgba (60, 42, 8, 0.5f));
    g.drawRoundedRectangle (top, kt, 0.5f * s);
    const float bv = 0.75f * s;
    juce::Path bevel;
    bevel.startNewSubPath (top.getX() + bv, top.getBottom() - kt - bv);
    bevel.lineTo (top.getX() + bv, top.getY() + kt + bv);
    bevel.lineTo (top.getRight() - kt - bv, top.getY() + bv);
    g.setColour (on ? rgba (255, 248, 226, 0.6f) : rgba (255, 252, 238, 0.5f));
    g.strokePath (bevel, juce::PathStrokeType (0.45f * s));

    // glints: the lit bottom edge of the rim, a bright line down its left side, a faint one on the right
    g.setColour (on ? rgba (255, 246, 215, 0.85f) : rgba (255, 250, 228, 0.75f));
    hLine (g, face.getX() + kr + 1.0f * s, face.getRight() - kr - 1.0f * s, face.getBottom() - 0.5f * s, 0.7f * s);
    g.setColour (on ? rgba (255, 244, 210, 0.7f) : rgba (255, 252, 236, 0.6f));
    g.drawLine (face.getX() + 0.45f * s, face.getY() + kr + 1.2f * s, face.getX() + 0.45f * s, face.getBottom() - kr, 0.55f * s);
    g.setColour (on ? rgba (255, 240, 200, 0.25f) : white (0.15f));
    g.drawLine (face.getRight() - 0.4f * s, face.getY() + face.getHeight() * 0.4f, face.getRight() - 0.4f * s, face.getBottom() - kr,
                0.45f * s);
}

void PanelLook::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool highlighted, bool down)
{
    auto area = b.getLocalBounds().toFloat().reduced (2.0f * s);
    const bool on = b.getToggleState();
    if (pal.lit)
    {
        drawKey (g, b.getLocalBounds().toFloat(), on, highlighted, down);
        area = keyFace (area, false).expanded (2.6f * s);
    }
    else
    {
        if (on)
        {
            g.setColour (down ? pal.accent.darker (0.2f) : pal.accent);
            g.fillRect (area);
        }
        else if (highlighted || down)
        {
            g.setColour (pal.text.withAlpha (down ? 0.18f : 0.08f));
            g.fillRect (area);
        }
        g.setColour (on ? pal.accent : pal.frame);
        g.drawRect (area, std::max (1.0f, s));
    }
    if (b.hasKeyboardFocus (false))
        drawFocusOutline (g, area);
}

juce::Rectangle<float> PanelLook::keyFace (juce::Rectangle<float> bounds, bool down) const
{
    // room for the frame and the shadow below; pressed, the cap moves down by 1.4
    const auto face = bounds.reduced (3.0f * s, 3.0f * s).withTrimmedBottom (1.5f * s);
    return down ? face.translated (0.0f, 1.4f * s) : face;
}

juce::Font PanelLook::getTextButtonFont (juce::TextButton&, int)
{
    // the key legends: matte paint, regular weight
    return pal.lit ? panelFont (false, 13.0f * 1.12f, 0.03f * 13.0f) : labelFont (12.0f);
}

void PanelLook::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool down)
{
    const auto font = getTextButtonFont (b, b.getHeight());
    g.setFont (font);
    g.setColour (keyInk (b.getToggleState()));
    // printed on the cap's face, which moves when pressed; centred by its capitals
    const auto area = keyLegendArea (b.getLocalBounds().toFloat(), down).translated (0.0f, -capitalsLift (font));
    g.drawFittedText (b.getButtonText(), area.toNearestInt(), juce::Justification::centred, 1, 0.8f);
}

juce::Rectangle<float> PanelLook::keyLegendArea (juce::Rectangle<float> bounds, bool down) const
{
    return pal.lit ? keyFace (bounds.reduced (2.0f * s), down).reduced (2.0f * s) : bounds.reduced (3.0f * s);
}

juce::Colour PanelLook::keyInk (bool on) const
{
    if (pal.lit)
        return on ? juce::Colour (0xff2a1606) : juce::Colour (0xff1a1917);
    return on ? pal.buttonOnText : pal.buttonText;
}

void PanelLook::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos, float minPos,
                                  float maxPos, juce::Slider::SliderStyle style, juce::Slider& slider)
{
    if (style != juce::Slider::LinearBar && style != juce::Slider::LinearBarVertical)
    {
        LookAndFeel_V4::drawLinearSlider (g, x, y, width, height, sliderPos, minPos, maxPos, style, slider);
        return;
    }
    // A value field: a display window showing the value; drag, arrow keys or double-click to type.
    const auto area = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (2.0f * s);
    drawDisplayWindow (g, area);
    if (slider.hasKeyboardFocus (true))
        drawFocusOutline (g, area);
}

juce::Label* PanelLook::createSliderTextBox (juce::Slider& slider)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (slider);
    l->setFont (numberFont (15.0f));
    l->setJustificationType (juce::Justification::centred);
    l->setColour (juce::Label::textColourId, pal.displayText);
    l->setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    l->setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
    l->setColour (juce::Label::textWhenEditingColourId, pal.displayText);
    l->setColour (juce::Label::backgroundWhenEditingColourId, pal.displayBg);
    l->setColour (juce::Label::outlineWhenEditingColourId, pal.accent);
    // the editor a double-click opens does not take the label's justification: centre it too, so
    // the figures stay where they were while they are typed
    l->onEditorShow = [l] {
        if (auto* ed = l->getCurrentTextEditor())
            ed->setJustification (juce::Justification::centred);
    };
    return l;
}

void PanelLook::drawLabel (juce::Graphics& g, juce::Label& label)
{
    // a value field's figures are drawn as every other readout's: they glow under the glass (lit),
    // and a decimal comma takes half a cell (every theme)
    if (!label.isBeingEdited() && dynamic_cast<juce::Slider*> (label.getParentComponent()) != nullptr)
    {
        g.setFont (getLabelFont (label));
        drawDisplayText (g, label.getText(), label.getLocalBounds().toFloat().translated (0.0f, 0.5f * s),
                         juce::Justification::centred, label.findColour (juce::Label::textColourId));
        return;
    }
    LookAndFeel_V4::drawLabel (g, label);
}
