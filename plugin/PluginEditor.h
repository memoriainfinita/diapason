// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "Look.h"
#include "PluginProcessor.h"
#include "Preferences.h"
#include "Views.h"

// The arc is always there. In the top right corner, small keys with symbols: PARTIALS and
// MEASUREMENT side by side, SETTINGS under MEASUREMENT. Each lights up and shows its part,
// independently; the window grows or shrinks to what is open. In the top left corner, DROP's red
// jewel. Display preferences are the person's and shared by every instance.
class DiapasonEditor : public juce::AudioProcessorEditor, private juce::Timer, private juce::ChangeListener
{
public:
    explicit DiapasonEditor (DiapasonProcessor&);
    ~DiapasonEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void applyPreferences();
    void updateSize();
    float baseHeight() const;
    // The device in the window: as large as fits at its own proportions, centred; the panel fills
    // the rest, so a host window of any size shows no gap of the host's background.
    juce::Rectangle<int> content() const;
    void updateTuning();
    void announce();

    DiapasonProcessor& processor;
    juce::SharedResourcePointer<Preferences> prefs;
    PanelLook look;

    ArcView arc { look };
    StatusView status { look };
    PartialsView partials { look };
    MeasurementView measurement { look };

    // settings
    GroupPanel settings { look, "SETTINGS" };
    ValueField a4, clock, tolerance;
    juce::AudioProcessorValueTreeState::SliderAttachment a4Attachment, clockAttachment;
    std::array<BankKey, 3> speedButtons, themeButtons;
    std::array<BankKey, 3> faceButtons; // the lit meter's face: cream, in the disc's light, or glass
    juce::TextButton reduceMotion { "ON" }; // a latching key: it stays in and lit while on
    std::vector<std::unique_ptr<ColourLampButton>> discButtons;

    // the keys in the panel's top right corner
    SymbolKey partialsButton { look, SymbolKey::Symbol::partials, "Partials" },
        measurementButton { look, SymbolKey::Symbol::measurement, "Measurement" },
        settingsButton { look, SymbolKey::Symbol::settings, "Settings" };

    // what applyPreferences last applied: it redoes the look and the layout only when they change,
    // since redoing the look rebuilds the value fields' text boxes and would end a drag in one
    bool applied = false;
    Preferences::Theme appliedTheme {};
    Preferences::DiscLight appliedDisc {};

    juce::ComponentBoundsConstrainer constrainer;
    juce::TooltipWindow tooltips { this };

    diapason::Frame frame;
    diapason::StrobeState strobe;
    std::uint64_t seenFrame = 0, seenStrobe = 0;
    // The holds below are kept in time, not in timer ticks: hosts and a busy message thread run the
    // timer slower than asked (measured about 55 Hz for 60), and the holds stretched with it.
    bool hasNote = false;
    double lastNoteMs = 0.0; // when the last frame with a note arrived
    TuneState state = TuneState::none;
    bool far = false;
    double needle = 0.0;
    double diamond = 0.0; // the in-tune diamond's light, faded toward where the reading is
    std::uint64_t lastDropped = 0;
    double droppedUntilMs = 0.0; // DROP is lit until then
    bool droppedLit = false;
    // VIBRATO's and DRIFT's readouts, which must not blink: they show after a few frames in a row
    // with their condition and are held for a moment after the last. update() runs every tick and
    // says when to take the value.
    struct LampLatch
    {
        int run = 0;
        double untilMs = 0.0;
        bool lit = false;
        bool update (bool newFrame, bool detected, double nowMs);
        bool on() const { return lit; }
    };
    LampLatch vibratoLamp, driftLamp;
    double vibratoRate = 0.0, vibratoDepth = 0.0, driftShown = 0.0; // the values shown

    juce::String lastAnnounced { "No note" }; // opening the window says nothing
    juce::uint32 lastAnnounceMs = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DiapasonEditor)
};
