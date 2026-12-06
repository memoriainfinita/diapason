// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "Look.h"
#include "diapason/strobe.h"

#include <array>

// A painted component that a screen reader reads as text. The editor keeps the text current.
class TextValueComponent : public juce::Component
{
public:
    void setAccessibleText (const juce::String& t) { text = t; }
    const juce::String& accessibleText() const { return text; }
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;

private:
    juce::String text;
};

enum class TuneState { none, flat, sharp, inTune, uncertain };

// Angle of the needle from the top, degrees, for a deviation in cents. The scale is expanded
// near zero: 1 c 15 deg, 2 c 28, 5 c 45, 10 c 60, 20 c 75, 50 c 90.
double needleDegrees (double cents);

// What the arc shows, prepared by the editor every tick.
struct ArcModel
{
    bool hasNote = false;
    juce::String note;          // "A4"
    juce::String cents;         // "−3.2 c"
    TuneState state = TuneState::none;
    bool far = false;           // more than 10 c out: both arrows
    float diamond = 0.0f;       // how lit the in-tune diamond is, 0..1, faded by the editor
    double needleDeg = 0.0;     // smoothed, signed, from the top
    juce::String reference;     // "A4 = 440.0 Hz", under the disc
    diapason::StrobeState strobe;
    int speed = 1;
    bool reduceMotion = false;
};

class ArcView : public TextValueComponent
{
public:
    explicit ArcView (PanelLook& l) : look (l) {}
    void setModel (const ArcModel& m) { model = m; repaint(); }
    // the lit theme's meter band: the printed face in cream or in the disc's light, or smoked glass
    void setFace (Preferences::MeterFace f)
    {
        if (f != meterFace)
        {
            meterFace = f;
            repaint();
        }
    }
    void paint (juce::Graphics&) override;
    static constexpr float kHeight = 353.0f; // at scale 1

private:
    void paintRings (juce::Graphics&, float cx, float cy, float r0, float ringW);
    void paintScale (juce::Graphics&, float cx, float cy, float radius);
    void paintIndicators (juce::Graphics&, float cx, float cy, float radius);
    void paintGlow (juce::Graphics&, const std::vector<std::pair<juce::Path, float>>& lit, juce::Rectangle<float> region);
    PanelLook& look;
    ArcModel model;
    Preferences::MeterFace meterFace = Preferences::MeterFace::cream;
    // the backlight's glow round the lit tiles: drawn small, blurred, laid over (kept between frames)
    juce::Image glowMask;
    std::vector<float> glowTiles, glowBlur, glowTmp;
};

// DROP, in the panel's top left corner: a red jewel with its name under it, lit for a moment
// each time the analysis falls behind and loses samples. A fault, not a reading of the note, so
// it is red and always there. It lies over the arc with the arc's bounds and lets the mouse through.
class StatusView : public TextValueComponent
{
public:
    explicit StatusView (PanelLook& l) : look (l) { setInterceptsMouseClicks (false, false); }
    void setDropped (bool on)
    {
        if (on != dropped)
        {
            dropped = on;
            repaint();
        }
    }
    void paint (juce::Graphics&) override;

private:
    PanelLook& look;
    bool dropped = false;
};

struct PartialRow
{
    int n = 0;
    bool has = false;
    juce::String cents, sd, level;
    float bright = 0.0f; // 0..1, the same brightness as its ring
};

class PartialsView : public TextValueComponent
{
public:
    explicit PartialsView (PanelLook& l) : look (l) {}
    void setRows (const std::array<PartialRow, diapason::kStrobeBands>& r) { rows = r; repaint(); }
    void paint (juce::Graphics&) override;
    static constexpr float kHeight = 196.0f;

private:
    PanelLook& look;
    std::array<PartialRow, diapason::kStrobeBands> rows;
};

struct Cell
{
    juce::String label, value;
};

class MeasurementView : public TextValueComponent
{
public:
    explicit MeasurementView (PanelLook& l) : look (l) {}
    // two to a row: frequency and inharmonicity, age and periodicity, vibrato and drift (these two
    // show a value only while they are detected)
    void setData (const std::array<Cell, 6>& c)
    {
        cells = c;
        repaint();
    }
    void paint (juce::Graphics&) override;
    static constexpr float kHeight = 204.0f;

private:
    PanelLook& look;
    std::array<Cell, 6> cells;
};

// A plain panel group: the frame with its title and the legends printed over its controls;
// the children and the legends are placed by the owner.
class GroupPanel : public juce::Component
{
public:
    struct Legend
    {
        float x = 0.0f, w = 0.0f, y = 0.0f; // the span it names and its height, in pixels
        juce::String text;
        bool brackets = false;
    };

    GroupPanel (PanelLook& l, const juce::String& t) : look (l), title (t) { setTitle (t); }
    void setGroupTitle (const juce::String& t)
    {
        title = t;
        setTitle (t);
        repaint();
    }
    void setLegends (std::vector<Legend> l) { legends = std::move (l); repaint(); }
    void paint (juce::Graphics& g) override
    {
        const float s = look.scale();
        look.drawGroup (g, getLocalBounds().toFloat().reduced (PanelLook::kGroupInset * s, 0.0f).withTrimmedTop (12.0f * s)
                               .withTrimmedBottom (4.0f * s), title);
        for (const auto& l : legends)
            look.drawLegend (g, l.x, l.w, l.y, l.text, l.brackets);
    }

private:
    PanelLook& look;
    juce::String title;
    std::vector<Legend> legends;
};

// A value in a display window that changes as plugin knobs do: drag up or down from wherever the
// click lands (the value does not jump to the mouse), by a fixed amount per pixel; Shift makes the
// steps ten times finer, and pressing or releasing it mid-drag carries on from where the value is.
class ValueField : public juce::Slider
{
public:
    ValueField() : juce::Slider (juce::Slider::LinearBarVertical, juce::Slider::TextBoxBelow)
    {
        setVelocityBasedMode (false);
        setSliderSnapsToMousePosition (false);
        setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
    }
    // the change per pixel of drag, in the value's units
    void setDragResolution (double perPixel) { resolution = perPixel; }
    void mouseDown (const juce::MouseEvent& e) override
    {
        fine = e.mods.isShiftDown();
        applySensitivity();
        juce::Slider::mouseDown (e);
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (e.mods.isShiftDown() != fine)
        {
            // restart the drag here, at the current value, with the other step
            fine = !fine;
            applySensitivity();
            juce::Slider::mouseDown (e);
            return;
        }
        juce::Slider::mouseDrag (e);
    }

private:
    void applySensitivity()
    {
        const double span = getMaximum() - getMinimum();
        const double px = span / (resolution * (fine ? 0.1 : 1.0));
        setMouseDragSensitivity (juce::jmax (1, juce::roundToInt (px)));
    }
    double resolution = 0.01;
    bool fine = false;
};

// A key in a bank: it overlaps its left neighbour by the frame they share, and the strip it lays
// over that neighbour still belongs to the neighbour.
class BankKey : public juce::TextButton
{
public:
    void setLeftMargin (float m) { margin = m; }
    bool hitTest (int x, int y) override
    {
        return static_cast<float> (x) >= margin && juce::TextButton::hitTest (x, y);
    }

private:
    float margin = 0.0f;
};

// A small square key with a symbol on its cap in place of a legend: the keys in the panel's top
// right corner that show or hide a part of the panel. Its name is its title and tooltip.
class SymbolKey : public BankKey
{
public:
    enum class Symbol { partials, measurement, settings };
    SymbolKey (PanelLook& l, Symbol sym, const juce::String& name) : look (l), symbol (sym)
    {
        setLabel (name);
        setClickingTogglesState (true);
    }
    void setLabel (const juce::String& name)
    {
        setButtonText (name);
        setTitle (name);
        setTooltip (name);
    }
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;

private:
    PanelLook& look;
    Symbol symbol;
};

// A jewel lamp button for the disc light colours: the chosen one is lit.
class ColourLampButton : public juce::Button
{
public:
    ColourLampButton (const juce::String& name, juce::Colour c, PanelLook& l) : juce::Button (name), colour (c), look (l)
    {
        setClickingTogglesState (true);
        setTitle (name);
    }
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;

private:
    juce::Colour colour;
    PanelLook& look;
};
