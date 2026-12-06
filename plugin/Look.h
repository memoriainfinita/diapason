// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "Preferences.h"

// Colours and drawing of the three themes. "Lit" is the front panel of an analogue instrument:
// painted metal, silk-screened labels, amber displays behind smoked glass, pilot lamps, square
// push buttons, a toggle switch and a backlit disc. "Dark" and "Light" are flat.
struct Palette
{
    Preferences::Theme theme = Preferences::Theme::lit;
    bool lit = true;
    juce::Colour background, text, dim, accent, unlit, frame;
    juce::Colour displayBg, displayText;
    juce::Colour discLight, discInk, discWindow;
    juce::Colour buttonFace, buttonText, buttonOnText;

    static Palette make (Preferences::Theme theme, Preferences::DiscLight light);
    static juce::Colour discColour (Preferences::DiscLight light);
};

class PanelLook : public juce::LookAndFeel_V4
{
public:
    PanelLook();
    void setPalette (const Palette& p, float scale);
    const Palette& palette() const { return pal; }
    float scale() const { return s; }

    // Lettering: Barlow Semi Condensed for the panel, Share Tech Mono for the digits in the
    // displays (fixed width, so changing values do not shift). Both embedded, SIL OFL 1.1.
    juce::Font labelFont (float size) const;   // silk-screened labels
    juce::Font boldFont (float size) const;    // key legends, group titles, the note
    juce::Font numberFont (float size) const;  // digits in displays and tables
    juce::Font noteFont (float size) const;
    // Lettering sized as on the design boards: `px` and `spacing` are the type size and letter
    // spacing in pixels at scale 1 there.
    juce::Font panelFont (bool bold, float px, float spacing = 0.0f) const;
    juce::Typeface::Ptr getTypefaceForFont (const juce::Font&) override;

    // Space between the window edge and a group frame, and inside a group frame (scale 1).
    static constexpr float kGroupInset = 10.0f;
    static constexpr float kGroupPadding = 9.0f;
    // From a group's frame to the controls and windows inside it, left and right, in every group.
    static constexpr float kContentInset = 15.0f;

    // The silk-screened capitals over controls and readouts (FREQUENCY, STROBE SPEED, VIBRATO).
    juce::Font legendFont() const;
    // How far up to move text centred in a box so that the middle of its capitals, not of the
    // font's whole line, falls on the box's middle.
    static float capitalsLift (const juce::Font&);
    // The text in capitals, accented letters included.
    static juce::String capitals (const juce::String&);

    // The panel's finish: black vinyl with a fine crinkle, lit from the upper left (lit only).
    void drawPanelTexture (juce::Graphics&, juce::Rectangle<int> bounds) const;
    // Text on a display: lit digits glow a little into the glass (lit only).
    void drawDisplayText (juce::Graphics&, const juce::String&, juce::Rectangle<float> area, juce::Justification,
                          juce::Colour) const;

    // A group the way instrument panels draw them: a frame engraved in the panel (lit) or a thin
    // rectangle (flat), its top line stopping on each side of the title. Titles and legends are
    // given as written and printed in capitals.
    void drawGroup (juce::Graphics&, juce::Rectangle<float> area, const juce::String& title) const;
    // A line engraved in the panel: dark where the cut falls into shadow, light on the wall below.
    void drawGroove (juce::Graphics&, const juce::Path&) const;
    // A silk-screened legend centred over the span [x, x + w] at height y; with brackets, printed
    // lines run from the legend to the ends of the span and turn down (keys and lamps).
    void drawLegend (juce::Graphics&, float x, float w, float y, const juce::String&, bool brackets) const;
    // A display window: smoked glass in a thin raised metal frame (lit) or an outline (flat).
    void drawDisplayWindow (juce::Graphics&, juce::Rectangle<float> area) const;
    // A filled circle: a lamp in the flat themes.
    void drawLamp (juce::Graphics&, juce::Point<float> centre, float radius, bool on,
                   juce::Colour colour) const;
    // A faceted jewel lamp in a turned bezel and a hex nut, lit from the upper left. `unit` is the
    // scale of its drawing: the lens is 11 units across in radius. Lit theme only.
    void drawJewelLamp (juce::Graphics&, juce::Point<float> centre, float unit, juce::Colour colour, bool on,
                        bool highlighted = false) const;
    // A cut-glass pilot of any outline (the arrows, the in-tune diamond) in a bezel of the arc's
    // metal, amber, lit from behind when on. Lit theme only.
    void drawPilot (juce::Graphics&, const std::vector<juce::Point<float>>& corners, bool on) const;
    // Slotted screws in the corners and a bevelled edge (lit only).
    void drawPanelDecoration (juce::Graphics&, juce::Rectangle<float> bounds) const;
    // The window's resize handle in the bottom right corner. Lit: the screw there is the handle, so
    // nothing is drawn over it but a glint while the pointer is on it. Dark and Light: a small grip.
    void drawCornerResizer (juce::Graphics&, int w, int h, bool isMouseOver, bool isMouseDragging) override;

    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted,
                               bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool highlighted, bool down) override;
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;
    // Where a key's legend or symbol goes inside its button's bounds (the cap's face, which sinks
    // when held down), and the colour it is printed in.
    juce::Rectangle<float> keyLegendArea (juce::Rectangle<float> bounds, bool down) const;
    juce::Colour keyInk (bool on) const;
    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height, float sliderPos, float minPos,
                           float maxPos, juce::Slider::SliderStyle, juce::Slider&) override;
    juce::Label* createSliderTextBox (juce::Slider&) override;
    // A list to choose from (the language): a display window with the choice in it.
    void drawComboBox (juce::Graphics&, int width, int height, bool down, int buttonX, int buttonY, int buttonW,
                       int buttonH, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Font getPopupMenuFont() override;
    void drawLabel (juce::Graphics&, juce::Label&) override;
    void drawFocusOutline (juce::Graphics&, juce::Rectangle<float> area) const;
    // A tile of the cloud in smoked glass, to fill with as a tiled image.
    const juce::Image& smokeTile() const;
    // A tile of the fine grain of the key caps and the meter's printed face.
    const juce::Image& grainTile() const;

private:
    // The face of a push key inside its button's bounds; it sinks a little while held down.
    juce::Rectangle<float> keyFace (juce::Rectangle<float> bounds, bool down) const;
    void drawKey (juce::Graphics&, juce::Rectangle<float> bounds, bool on, bool highlighted, bool down) const;

    Palette pal;
    float s = 1.0f;
    juce::Typeface::Ptr medium, semibold, mono;
    mutable juce::Image texture; // cached per size and scale
    mutable float textureScale = 0.0f;
    mutable juce::Image grain, smoke;
};
