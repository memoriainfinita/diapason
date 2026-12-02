// SPDX-License-Identifier: AGPL-3.0-or-later
#include "PluginEditor.h"

#include <cmath>

#if JUCE_WINDOWS
 #include "AnnounceWindows.h"
#endif

namespace
{
constexpr float kBaseWidth = 560.0f;
constexpr float kMinWidth = 380.0f, kMaxWidth = 1400.0f; // the device's width, scaled
constexpr float kSettingsH = 212.0f;
constexpr float kKeySize = 32.0f;  // the square keys in the panel's top right corner
// the meter face keys, left to right, and the face each one picks
constexpr Preferences::MeterFace kFaceKeys[] { Preferences::MeterFace::cream, Preferences::MeterFace::disc,
                                               Preferences::MeterFace::glass };
constexpr int kTimerHz = 60;
constexpr double kQuietMs = 500.0;       // a note goes out half a second after the last frame with one
constexpr double kDroppedHoldMs = 2000.0; // DROP stays lit two seconds after the last lost sample
// VIBRATO and DRIFT are per-frame tests (a frame every 20 ms); near their thresholds their readouts
// would blink. A value shows after this many frames in a row with the condition and stays for a
// while after the last one.
constexpr int kLampFramesToLight = 3;
constexpr double kLampHoldMs = 750.0;
constexpr double kDiamondNear = 0.45;   // the diamond's light at the tolerance's edge, not yet in tune
constexpr double kDiamondFollow = 0.2;  // per tick: about 80 ms to close most of the way

const char* const kNoteNames[] { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };

juce::String noteName (int midi)
{
    const int pc = ((midi % 12) + 12) % 12;
    return juce::String (kNoteNames[pc]) + juce::String (midi / 12 - 1);
}

const juce::String kMinus = juce::String (juce::CharPointer_UTF8 ("\xe2\x88\x92"));
const juce::String kPlusMinus = juce::String (juce::CharPointer_UTF8 ("\xc2\xb1"));

// juce::String (double, 0) means "as many decimals as needed", not none
juce::String fixed (double v, int decimals)
{
    return decimals <= 0 ? juce::String (juce::roundToInt (v)) : juce::String (v, decimals);
}

juce::String signedText (double v, int decimals)
{
    const auto body = fixed (std::abs (v), decimals);
    if (body.getDoubleValue() == 0.0)
        return body;
    return (v < 0.0 ? kMinus : juce::String ("+")) + body;
}

// decimals that show the uncertainty's first significant digit, within [lo, hi]
int decimalsFor (double sigma, int lo, int hi)
{
    if (!(sigma > 0.0))
        return hi;
    return juce::jlimit (lo, hi, 1 - static_cast<int> (std::floor (std::log10 (sigma))));
}

// "± 0.00000" would claim a perfect measurement; below the last shown digit say "< 0.00001"
juce::String sdText (double sigma, int decimals)
{
    const double step = std::pow (10.0, -decimals);
    if (sigma < 0.5 * step)
        return "< " + juce::String (step, decimals);
    return kPlusMinus + " " + juce::String (sigma, decimals);
}

const char* const kDiscNames[] { "Warm white", "Amber", "Green", "Ice blue", "Red" };
} // namespace

bool DiapasonEditor::LampLatch::update (bool newFrame, bool detected, double nowMs)
{
    if (newFrame)
    {
        run = detected ? run + 1 : 0;
        if (run >= kLampFramesToLight)
        {
            untilMs = nowMs + kLampHoldMs;
            lit = true;
            return true;
        }
    }
    lit = nowMs < untilMs;
    return false;
}

DiapasonEditor::DiapasonEditor (DiapasonProcessor& p)
    : AudioProcessorEditor (p),
      processor (p),
      a4Attachment (p.parameters, "a4", a4),
      clockAttachment (p.parameters, "clock_ppm", clock)
{
    setLookAndFeel (&look);
    setFocusContainerType (FocusContainerType::keyboardFocusContainer);
    setTitle ("diapason");

    arc.setTitle ("Tuning");
    status.setTitle ("Status");
    partials.setTitle ("Partials");
    measurement.setTitle ("Measurement");
    // DROP lies over the arc, in its free top left corner
    for (auto* c : std::initializer_list<juce::Component*> { &arc, &status, &partials, &measurement, &settings })
        addAndMakeVisible (*c);

    // --- settings: a front panel, each control's legend printed above it (painted by the group)
    // Value fields as on other plugins: drag up or down from wherever you click, Shift for fine
    // steps; the arrow keys, the mouse wheel, or a double-click to type
    for (auto* sl : { &a4, &clock, &tolerance })
    {
        sl->setTextBoxIsEditable (true);
        settings.addAndMakeVisible (*sl);
    }
    a4.setDragResolution (0.1);          // Hz per pixel
    clock.setDragResolution (1.0);       // ppm per pixel
    tolerance.setDragResolution (0.025); // cents per pixel
    a4.setTitle ("A4 reference");
    a4.setTooltip ("Reference pitch. Drag up or down (Shift for fine steps), use the arrow keys, or double-click to type");
    a4.textFromValueFunction = [] (double v) { return juce::String (v, 2) + " Hz"; };
    a4.valueFromTextFunction = [] (const juce::String& t) { return t.getDoubleValue(); };
    clock.setTitle ("Clock correction");
    clock.setTooltip ("Measured error of the audio interface's clock; every reading is corrected by it");
    clock.textFromValueFunction = [] (double v) {
        const bool whole = std::abs (v - std::round (v)) < 1e-6;
        return signedText (v, whole ? 0 : 2) + " ppm";
    };
    clock.valueFromTextFunction = [] (const juce::String& t) { return t.replace (kMinus, "-").getDoubleValue(); };
    tolerance.setTitle ("In tune within");
    tolerance.setTooltip ("Deviation, in cents, accepted as in tune");
    tolerance.setRange (0.1, 10.0, 0.1);
    tolerance.textFromValueFunction = [] (double v) { return juce::String (v, 1) + " c"; };
    tolerance.valueFromTextFunction = [] (const juce::String& t) { return t.getDoubleValue(); };
    tolerance.onValueChange = [this] { prefs->setTolerance (tolerance.getValue()); };
    for (auto* sl : { &a4, &clock, &tolerance })
        sl->updateText();

    const char* speeds[] { "100 %", "200 %", "400 %" };
    const char* themes[] { "Dark", "Light", "Lit" };
    for (int k = 0; k < 3; ++k)
    {
        auto& sb = speedButtons[static_cast<size_t> (k)];
        sb.setButtonText (speeds[k]);
        sb.setTitle (juce::String ("Strobe speed ") + speeds[k]);
        sb.setClickingTogglesState (true);
        sb.setRadioGroupId (1);
        sb.onClick = [this, k] {
            if (speedButtons[static_cast<size_t> (k)].getToggleState())
                prefs->setStrobeSpeed (1 << k);
        };
        settings.addAndMakeVisible (sb);

        auto& tb = themeButtons[static_cast<size_t> (k)];
        tb.setButtonText (themes[k]);
        tb.setTitle (juce::String ("Theme ") + themes[k]);
        tb.setClickingTogglesState (true);
        tb.setRadioGroupId (2);
        tb.onClick = [this, k] {
            if (themeButtons[static_cast<size_t> (k)].getToggleState())
                prefs->setTheme (static_cast<Preferences::Theme> (k));
        };
        settings.addAndMakeVisible (tb);
    }
    const char* faces[] { "Cream", "Disc", "Glass" };
    for (int k = 0; k < 3; ++k)
    {
        auto& fb = faceButtons[static_cast<size_t> (k)];
        fb.setButtonText (faces[k]);
        fb.setTitle (juce::String ("Meter face ") + faces[k]);
        fb.setClickingTogglesState (true);
        fb.setRadioGroupId (4);
        fb.onClick = [this, k] {
            if (faceButtons[static_cast<size_t> (k)].getToggleState())
                prefs->setMeterFace (kFaceKeys[k]);
        };
        settings.addChildComponent (fb);
    }
    reduceMotion.setTitle ("Reduce motion");
    reduceMotion.setClickingTogglesState (true);
    reduceMotion.setTooltip ("Keep the strobe still; brightness still shows how reliable each partial is");
    reduceMotion.onClick = [this] { prefs->setReduceMotion (reduceMotion.getToggleState()); };
    settings.addAndMakeVisible (reduceMotion);
    for (int k = 0; k < 5; ++k)
    {
        auto b = std::make_unique<ColourLampButton> (juce::String ("Disc light ") + kDiscNames[k],
                                                     Palette::discColour (static_cast<Preferences::DiscLight> (k)), look);
        b->setRadioGroupId (3);
        b->setTooltip (kDiscNames[k]);
        b->onClick = [this, k] {
            if (discButtons[static_cast<size_t> (k)]->getToggleState())
                prefs->setDiscLight (static_cast<Preferences::DiscLight> (k));
        };
        settings.addAndMakeVisible (*b);
        discButtons.push_back (std::move (b));
    }

    // --- the keys in the panel's top right corner
    partialsButton.setTooltip ("Partials");
    measurementButton.setTooltip ("Measurement");
    settingsButton.setTooltip ("Settings");
    for (auto* b : { &partialsButton, &measurementButton, &settingsButton })
        addAndMakeVisible (*b);
    // A click on a key presses it; it does not leave a focus mark on it. The keyboard still
    // reaches every control with Tab, and then the focus shows.
    for (auto* c : std::initializer_list<juce::Component*> { &partialsButton, &measurementButton, &settingsButton, &reduceMotion,
                                                             &speedButtons[0], &speedButtons[1], &speedButtons[2],
                                                             &themeButtons[0], &themeButtons[1], &themeButtons[2],
                                                             &faceButtons[0], &faceButtons[1], &faceButtons[2] })
        c->setMouseClickGrabsKeyboardFocus (false);
    for (auto& b : discButtons)
        b->setMouseClickGrabsKeyboardFocus (false);

    partialsButton.onClick = [this] { prefs->setShowPartials (partialsButton.getToggleState()); };
    measurementButton.onClick = [this] { prefs->setShowMeasurement (measurementButton.getToggleState()); };
    settingsButton.onClick = [this] { prefs->setShowSettings (settingsButton.getToggleState()); };

    prefs->addChangeListener (this);
    setResizable (true, true);
    setConstrainer (&constrainer);
    setSize (static_cast<int> (kBaseWidth), static_cast<int> (baseHeight()));
    applyPreferences();
    // DROP lights for losses from now on, not for those before the window opened
    lastDropped = processor.droppedSamples();
    updateTuning();
    startTimerHz (kTimerHz);
}

DiapasonEditor::~DiapasonEditor()
{
    stopTimer();
    prefs->removeChangeListener (this);
    setLookAndFeel (nullptr);
}

float DiapasonEditor::baseHeight() const
{
    // under the last part's frame, room for the screws in the bottom corners (they sit 10 from the
    // edge, 5 in radius); the arc alone leaves them room of itself
    constexpr float kFootH = 20.0f;
    float h = ArcView::kHeight;
    if (prefs->showPartials() || prefs->showMeasurement() || prefs->showSettings())
        h += kFootH;
    if (prefs->showPartials())
        h += PartialsView::kHeight;
    if (prefs->showMeasurement())
        h += MeasurementView::kHeight;
    if (prefs->showSettings())
        h += kSettingsH;
    return h;
}

juce::Rectangle<int> DiapasonEditor::content() const
{
    const float w = static_cast<float> (getWidth()), h = static_cast<float> (getHeight()), base = baseHeight();
    const float s = juce::jlimit (kMinWidth / kBaseWidth, kMaxWidth / kBaseWidth, std::min (w / kBaseWidth, h / base));
    const int cw = static_cast<int> (std::round (kBaseWidth * s)), ch = static_cast<int> (std::round (base * s));
    return { (getWidth() - cw) / 2, (getHeight() - ch) / 2, cw, ch };
}

void DiapasonEditor::updateSize()
{
    // Any size the host gives is taken (the device centred in it); the window asks for the device's
    // own size at the scale it has, so it grows and shrinks with the parts that are open.
    const float base = baseHeight();
    constrainer.setMinimumSize (static_cast<int> (kMinWidth), static_cast<int> (std::round (kMinWidth * base / kBaseWidth)));
    constrainer.setMaximumSize (4096, 4096);
    // the scale last laid out: content() would already measure against the new height
    const float s = look.scale() > 0.0f ? look.scale() : 1.0f;
    setSize (static_cast<int> (std::round (kBaseWidth * s)), static_cast<int> (std::round (base * s)));
}

void DiapasonEditor::changeListenerCallback (juce::ChangeBroadcaster*)
{
    applyPreferences();
}

void DiapasonEditor::applyPreferences()
{
    const auto theme = prefs->theme();
    const bool lookChanged = !applied || theme != appliedTheme || prefs->discLight() != appliedDisc;
    const bool layoutChanged = !applied || partials.isVisible() != prefs->showPartials()
                               || measurement.isVisible() != prefs->showMeasurement() || settings.isVisible() != prefs->showSettings();
    applied = true;
    appliedTheme = theme;
    appliedDisc = prefs->discLight();
    if (lookChanged)
        look.setPalette (Palette::make (theme, prefs->discLight()), static_cast<float> (content().getWidth()) / kBaseWidth);

    partialsButton.setToggleState (prefs->showPartials(), juce::dontSendNotification);
    measurementButton.setToggleState (prefs->showMeasurement(), juce::dontSendNotification);
    settingsButton.setToggleState (prefs->showSettings(), juce::dontSendNotification);
    const int speed = prefs->strobeSpeed();
    for (int k = 0; k < 3; ++k)
    {
        speedButtons[static_cast<size_t> (k)].setToggleState ((1 << k) == speed, juce::dontSendNotification);
        themeButtons[static_cast<size_t> (k)].setToggleState (k == static_cast<int> (theme), juce::dontSendNotification);
    }
    for (int k = 0; k < 5; ++k)
        discButtons[static_cast<size_t> (k)]->setToggleState (k == static_cast<int> (prefs->discLight()),
                                                              juce::dontSendNotification);
    reduceMotion.setToggleState (prefs->reduceMotion(), juce::dontSendNotification);
    // the meter's face is the lit theme's: the choice shows only there
    const auto face = prefs->meterFace();
    for (int k = 0; k < 3; ++k)
    {
        faceButtons[static_cast<size_t> (k)].setToggleState (kFaceKeys[k] == face, juce::dontSendNotification);
        faceButtons[static_cast<size_t> (k)].setVisible (theme == Preferences::Theme::lit);
    }
    arc.setFace (face);
    tolerance.setValue (prefs->tolerance(), juce::dontSendNotification);

    partials.setVisible (prefs->showPartials());
    measurement.setVisible (prefs->showMeasurement());
    settings.setVisible (prefs->showSettings());

    if (lookChanged)
        sendLookAndFeelChange();
    if (layoutChanged || lookChanged)
    {
        updateSize();
        resized();
    }
    repaint();
}

void DiapasonEditor::paint (juce::Graphics& g)
{
    const auto& pal = look.palette();
    g.fillAll (pal.background);
    look.drawPanelTexture (g, getLocalBounds());
    look.drawPanelDecoration (g, getLocalBounds().toFloat());
}

void DiapasonEditor::resized()
{
    const auto box = content();
    const float s = static_cast<float> (box.getWidth()) / kBaseWidth;
    if (std::abs (s - look.scale()) > 1e-4f)
    {
        look.setPalette (look.palette(), s);
        sendLookAndFeelChange();
    }
    auto area = box;
    auto take = [&] (float h) { return area.removeFromTop (static_cast<int> (std::round (h * s))); };

    arc.setBounds (take (ArcView::kHeight));
    status.setBounds (arc.getBounds());
    if (partials.isVisible())
        partials.setBounds (take (PartialsView::kHeight));
    if (measurement.isVisible())
        measurement.setBounds (take (MeasurementView::kHeight));
    if (settings.isVisible())
        settings.setBounds (take (kSettingsH));

    // the keys in the top right corner, as far in from the edges as DROP is in the other: PARTIALS
    // and MEASUREMENT side by side, SETTINGS under MEASUREMENT, so the three follow the arc's
    // curve; each its own key with a little panel between them, not a bank sharing frames
    {
        const float k = kKeySize * s, step = k + 4.0f * s;
        const float x = static_cast<float> (box.getRight()) - 22.0f * s - k, y = static_cast<float> (box.getY()) + 22.0f * s;
        partialsButton.setBounds (juce::Rectangle<float> (x - step, y, k, k).toNearestInt());
        measurementButton.setBounds (juce::Rectangle<float> (x, y, k, k).toNearestInt());
        settingsButton.setBounds (juce::Rectangle<float> (x, y + step, k, k).toNearestInt());
    }

    // Settings as a front panel: the three values side by side; strobe speed and theme in banks of
    // keys at either side with reduce motion between them; the disc light's jewels across the middle.
    {
        const float w = static_cast<float> (settings.getWidth());
        const float x0 = (PanelLook::kGroupInset + PanelLook::kContentInset) * s, x1 = w - x0;
        std::vector<GroupPanel::Legend> legends;
        auto place = [] (juce::Component& c, juce::Rectangle<float> r) { c.setBounds (r.toNearestInt()); };

        const float fw = 150.0f * s, fgap = (x1 - x0 - 3.0f * fw) * 0.5f;
        juce::Slider* fields[] { &a4, &clock, &tolerance };
        const char* names[] { "A4", "CLOCK", "IN TUNE WITHIN" };
        for (int k = 0; k < 3; ++k)
        {
            const float x = x0 + static_cast<float> (k) * (fw + fgap);
            legends.push_back ({ x, fw, 31.0f * s, names[k], false });
            // the slider draws its window 2 inside its bounds
            place (*fields[k], juce::Rectangle<float> (x, 44.0f * s, fw, 26.0f * s).expanded (2.0f * s));
        }

        // neighbouring keys in a bank share the frame between them: each next key starts one frame
        // width in, so its frame covers the previous one's
        // (flat keys are plain outlines 2 inside their bounds: there the neighbours share one line)
        const float ky = 96.0f * s, kh = 32.0f * s, kw = 64.0f * s;
        const float overlap = (look.palette().lit ? 7.4f : 4.0f) * s, step = kw - overlap, bw = 3.0f * step + overlap;
        for (int k = 1; k < 3; ++k)
        {
            speedButtons[static_cast<size_t> (k)].setLeftMargin (overlap * 0.5f);
            themeButtons[static_cast<size_t> (k)].setLeftMargin (overlap * 0.5f);
        }
        for (int k = 1; k < 3; ++k)
            faceButtons[static_cast<size_t> (k)].setLeftMargin (overlap * 0.5f);
        legends.push_back ({ x0, bw, 87.0f * s, "STROBE SPEED", true });
        legends.push_back ({ x1 - bw, bw, 87.0f * s, "THEME", true });
        for (int k = 0; k < 3; ++k)
        {
            const float dx = static_cast<float> (k) * step;
            place (speedButtons[static_cast<size_t> (k)], { x0 + dx, ky, kw, kh });
            place (themeButtons[static_cast<size_t> (k)], { x1 - bw + dx, ky, kw, kh });
        }
        const float mw = 76.0f * s;
        legends.push_back ({ w * 0.5f - mw * 0.5f - 14.0f * s, mw + 28.0f * s, 87.0f * s, "REDUCE MOTION", true });
        place (reduceMotion, { w * 0.5f - mw * 0.5f, ky, mw, kh });

        // the disc light's jewels across the middle; in the lit theme they move under the strobe
        // speed, and the meter's face takes the place under the theme, in a bank of three like it
        const bool lit = look.palette().lit;
        // (in the lit theme the jewels close up so the group is as wide as the bank above it)
        const float jstep = lit ? (bw - 32.0f * s) / 4.0f : 44.0f * s, jw = 4.0f * jstep;
        const float jx = lit ? x0 + 16.0f * s : w * 0.5f - jw * 0.5f; // the first jewel's centre
        legends.push_back ({ jx - 16.0f * s, jw + 32.0f * s, 146.0f * s, "DISC LIGHT", true });
        for (size_t k = 0; k < discButtons.size(); ++k)
            place (*discButtons[k], juce::Rectangle<float> (jstep, jstep).withCentre ({ jx + static_cast<float> (k) * jstep, 170.0f * s }));
        if (lit)
        {
            legends.push_back ({ x1 - bw, bw, 146.0f * s, "METER", true });
            for (int k = 0; k < 3; ++k)
                place (faceButtons[static_cast<size_t> (k)], { x1 - bw + static_cast<float> (k) * step, 155.0f * s, kw, kh });
        }
        settings.setLegends (std::move (legends));
    }
}

void DiapasonEditor::timerCallback()
{
    const bool newFrame = processor.latestFrame (frame, seenFrame);
    processor.latestStrobe (strobe, seenStrobe);
    const double now = juce::Time::getMillisecondCounterHiRes();
    // a note holds until half a second passes without a frame that has one
    if (newFrame && frame.has_note)
    {
        hasNote = true;
        lastNoteMs = now;
    }
    else if (hasNote && now - lastNoteMs >= kQuietMs)
    {
        hasNote = false;
    }
    const auto& n = frame.note;
    if (vibratoLamp.update (newFrame, frame.has_note && n.vibrato, now))
    {
        vibratoRate = n.vibrato_rate_hz;
        vibratoDepth = n.vibrato_depth_cents;
    }
    if (driftLamp.update (newFrame, frame.has_note && n.drift_cents_per_s != 0.0, now))
        driftShown = n.drift_cents_per_s;
    if (const auto d = processor.droppedSamples(); d > lastDropped)
    {
        lastDropped = d;
        droppedUntilMs = now + kDroppedHoldMs;
    }
    droppedLit = now < droppedUntilMs;
    updateTuning();
}

void DiapasonEditor::updateTuning()
{
    const auto& r = frame.note;
    const double tol = prefs->tolerance();
    const double a4Hz = processor.parameters.getRawParameterValue ("a4")->load();

    // State, with a little hysteresis so the lamps do not flicker at the edges.
    if (!hasNote)
    {
        state = TuneState::none;
        far = false;
    }
    else
    {
        const double c = std::abs (r.cents), twoSigma = 2.0 * r.uncertainty_cents;
        const bool stays = state == TuneState::inTune && c <= tol * 1.1 + 0.02 && twoSigma <= tol * 1.1;
        if (stays || (c <= tol && twoSigma <= tol))
            state = TuneState::inTune;
        else if (c <= tol)
            state = TuneState::uncertain;
        else
            state = r.cents < 0.0 ? TuneState::flat : TuneState::sharp;
        far = far ? c > 9.0 : c > 10.0;
        needle += 0.35 * (needleDegrees (r.cents) - needle);
    }

    // The diamond's light: it starts to glow at three times the tolerance, comes up to a little
    // under half by the tolerance's edge, and only an in-tune reading lights it fully. The light
    // follows in about a twelfth of a second, so it fades rather than snaps.
    double diamondTarget = 0.0;
    if (state == TuneState::inTune)
        diamondTarget = 1.0;
    else if (hasNote)
        diamondTarget = kDiamondNear * juce::jlimit (0.0, 1.0, (3.0 * tol - std::abs (r.cents)) / (2.0 * tol));
    diamond += kDiamondFollow * (diamondTarget - diamond);

    ArcModel m;
    m.hasNote = hasNote;
    m.note = noteName (r.midi);
    m.cents = signedText (r.cents, 1) + " c";
    m.state = state;
    m.far = far;
    m.diamond = static_cast<float> (diamond);
    m.needleDeg = needle;
    m.a4 = a4Hz;
    m.strobe = strobe;
    m.speed = prefs->strobeSpeed();
    m.reduceMotion = prefs->reduceMotion();
    arc.setModel (m);

    status.setDropped (droppedLit);
    status.setAccessibleText (droppedLit ? "Samples dropped: " + juce::String (static_cast<juce::int64> (lastDropped))
                                             : juce::String ("No samples dropped"));

    // partials, against n times the equal-tempered note
    const double fRef = a4Hz * std::pow (2.0, (r.midi - 69) / 12.0);
    std::array<PartialRow, diapason::kStrobeBands> rows;
    juce::String partialsText;
    for (int n = 1; n <= diapason::kStrobeBands; ++n)
    {
        auto& row = rows[static_cast<size_t> (n - 1)];
        row.n = n;
        if (!hasNote)
            continue;
        for (int i = 0; i < r.partial_count; ++i)
        {
            const auto& p = r.partials[static_cast<size_t> (i)];
            if (p.n != n || !(p.f_hz > 0.0) || !(fRef > 0.0))
                continue;
            const double c = 1200.0 * std::log2 (p.f_hz / (n * fRef));
            const int dec = decimalsFor (p.uncertainty_cents, 2, 5);
            row.has = true;
            row.cents = signedText (c, dec) + " c";
            row.sd = sdText (p.uncertainty_cents, dec);
            row.level = signedText (p.level_db, 0) + " dB";
            const auto& band = strobe.bands[static_cast<size_t> (n - 1)];
            row.bright = strobe.active ? static_cast<float> (juce::jlimit (0.0, 1.0, (0.4 - band.phase_sd) / 0.24)) : 0.0f;
            partialsText << "Partial " << n << ": " << row.cents << " " << row.sd << ", " << row.level << ". ";
        }
    }
    partials.setRows (rows);
    partials.setAccessibleText (partialsText.isEmpty() ? juce::String ("No partials") : partialsText);

    std::array<Cell, 6> cells { Cell { "FREQUENCY", {} }, Cell { "INHARMONICITY", {} }, Cell { "AGE", {} },
                                Cell { "PERIODICITY", {} }, Cell { "VIBRATO", {} }, Cell { "DRIFT", {} } };
    if (hasNote)
    {
        const double sigmaHz = r.f0_hz * (std::pow (2.0, r.uncertainty_cents / 1200.0) - 1.0);
        const int dec = decimalsFor (sigmaHz, 1, 6);
        cells[0].value = juce::String (r.f0_hz, dec) + " Hz " + sdText (sigmaHz, dec);
        if (r.has_b) // no "-0.000000" for a harmonic sound
            cells[1].value = "B " + juce::String (std::abs (r.inharmonicity_b) < 5e-7 ? 0.0 : r.inharmonicity_b, 6);
        cells[2].value = fixed (r.age_s * 1000.0, 0) + " ms";
        if (r.confidence >= 0.0)
            cells[3].value = juce::String (r.confidence, 2);
        if (vibratoLamp.on())
            cells[4].value = juce::String (vibratoRate, 1) + " Hz  " + fixed (vibratoDepth, vibratoDepth >= 10.0 ? 0 : 1) + " c";
        if (driftLamp.on())
            cells[5].value = signedText (driftShown, 1) + " c/s";
    }
    measurement.setData (cells);
    juce::String mt;
    for (const auto& c : cells)
        if (c.value.isNotEmpty())
            mt << c.label.toLowerCase() << " " << c.value << ". ";
    measurement.setAccessibleText (mt);

    announce();
}

void DiapasonEditor::announce()
{
    juce::String key, text;
    if (!hasNote)
    {
        key = text = "No note";
    }
    else
    {
        const auto& r = frame.note;
        const auto note = noteName (r.midi);
        switch (state)
        {
            case TuneState::inTune:    key = note + " in tune"; text = key; break;
            case TuneState::uncertain: key = note + " uncertain"; text = key; break;
            case TuneState::flat:
                key = note + " flat";
                text = key + " " + juce::String (std::abs (r.cents), 1) + " cents";
                break;
            case TuneState::sharp:
                key = note + " sharp";
                text = key + " " + juce::String (std::abs (r.cents), 1) + " cents";
                break;
            case TuneState::none: break;
        }
    }
    arc.setAccessibleText (text);
    const auto now = juce::Time::getMillisecondCounter();
    if (key == lastAnnounced || now - lastAnnounceMs < 600)
        return;
    lastAnnounced = key;
    lastAnnounceMs = now;
   #if JUCE_WINDOWS
    // not postAnnouncement: on Windows it speaks through SAPI (see AnnounceWindows.cpp)
    if (auto* handler = arc.getAccessibilityHandler())
        diapasonAnnounceWindows (handler->getNativeImplementation(), text.toWideCharPointer());
   #else
    juce::AccessibilityHandler::postAnnouncement (text, juce::AccessibilityHandler::AnnouncementPriority::medium);
   #endif
}
