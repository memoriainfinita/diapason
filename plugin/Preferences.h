// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

// The person's display preferences, shared by every open instance and kept between sessions in
// the user's application data folder. Two programs may be open at once (a host and the standalone
// application): each writes only what was changed in it, and takes what the other wrote. What belongs
// to a project (A4, clock correction) stays in the plugin's parameters instead. Message thread only.
class Preferences : public juce::ChangeBroadcaster, private juce::Timer
{
public:
    enum class Theme { dark = 0, light = 1, lit = 2 };
    enum class DiscLight { warmWhite = 0, amber = 1, green = 2, iceBlue = 3, red = 4 };
    // The face of the lit theme's meter band: printed cream lit from behind, smoked glass, or the
    // printed face lit in the disc's light, as if one lamp lit both.
    enum class MeterFace { cream = 0, glass = 1, disc = 2 };

    // In diapason/preferences.settings. Up to 0.1.1 they were in diapason/diapason.settings, which
    // on Windows is also where JUCE's standalone application keeps its own state: two files open
    // on one, each saving its own copy over the other's. The first run of a later version takes
    // the preferences from there; that file is left to the application.
    Preferences()
    {
        juce::PropertiesFile::Options o;
        o.filenameSuffix = ".settings";
        o.folderName = "diapason";
        o.osxLibrarySubFolder = "Application Support";
        o.storageFormat = juce::PropertiesFile::storeAsXML;
        o.millisecondsBeforeSaving = -1; // saved by save(), not on its own
        const auto current = fileNamed (o, "preferences");
        const bool fresh = !current.existsAsFile();
        file = std::make_unique<juce::PropertiesFile> (current, o);
        if (fresh)
            takeFrom (fileNamed (o, "diapason"), o);
        written = current.getLastModificationTime();
        startTimer (kSyncMs);
    }

    ~Preferences() override { save(); }

    Theme theme() const { return static_cast<Theme> (juce::jlimit (0, 2, file->getIntValue ("theme", 2))); }
    DiscLight discLight() const { return static_cast<DiscLight> (juce::jlimit (0, 4, file->getIntValue ("disc_light", 0))); }
    MeterFace meterFace() const { return static_cast<MeterFace> (juce::jlimit (0, 2, file->getIntValue ("meter_face", 0))); }
    int strobeSpeed() const // 1, 2 or 4
    {
        const int s = file->getIntValue ("strobe_speed", 1);
        return s == 2 || s == 4 ? s : 1;
    }
    double tolerance() const { return juce::jlimit (0.1, 10.0, file->getDoubleValue ("tolerance_cents", 1.0)); }
    bool reduceMotion() const { return file->getBoolValue ("reduce_motion", false); }
    bool showPartials() const { return file->getBoolValue ("show_partials", false); }
    bool showMeasurement() const { return file->getBoolValue ("show_measurement", false); }
    bool showSettings() const { return file->getBoolValue ("show_settings", false); }
    // The interface language: "system" (the default) follows the system's; else a code from
    // plugin/lang, "en" for English.
    juce::String language() const { return file->getValue ("language", "system"); }
    // How notes are named: -1 (the default) as the language names them, else a lang::Naming.
    int noteNaming() const { return juce::jlimit (-1, 2, file->getIntValue ("note_names", -1)); }

    void setTheme (Theme t) { set ("theme", static_cast<int> (t)); }
    void setDiscLight (DiscLight d) { set ("disc_light", static_cast<int> (d)); }
    void setMeterFace (MeterFace f) { set ("meter_face", static_cast<int> (f)); }
    void setStrobeSpeed (int s) { set ("strobe_speed", s); }
    void setTolerance (double c) { set ("tolerance_cents", juce::jlimit (0.1, 10.0, c)); }
    void setReduceMotion (bool b) { set ("reduce_motion", b); }
    void setShowPartials (bool b) { set ("show_partials", b); }
    void setShowMeasurement (bool b) { set ("show_measurement", b); }
    void setShowSettings (bool b) { set ("show_settings", b); }
    void setLanguage (const juce::String& code) { set ("language", code); }
    void setNoteNaming (int n) { set ("note_names", juce::jlimit (-1, 2, n)); }

private:
    static constexpr int kSyncMs = 1000;

    void timerCallback() override
    {
        if (changed.size() > 0)
            save();
        else if (file->getFile().getLastModificationTime() != written)
        {
            // another program saved its changes
            written = file->getFile().getLastModificationTime();
            if (file->reload())
                sendChangeMessage();
        }
    }

    // What was changed here, over what the file holds now.
    void save()
    {
        if (changed.size() == 0)
            return;
        const bool locked = lock.enter (200); // never hold the interface for a program that hangs
        file->reload();
        for (const auto& key : changed.getAllKeys())
            file->setValue (key, changed[key]);
        const bool saved = file->save();
        written = file->getFile().getLastModificationTime();
        if (locked)
            lock.exit();
        if (!saved)
            return; // tried again at the next turn
        changed.clear();
        sendChangeMessage(); // the file may have brought changes from the other program too
    }

    static juce::File fileNamed (juce::PropertiesFile::Options o, const juce::String& name)
    {
        o.applicationName = name;
       #if JUCE_LINUX || JUCE_BSD
        // JUCE would put the folder straight in the home directory: follow the XDG base
        // directories instead ($XDG_CONFIG_HOME, or ~/.config when unset or not absolute).
        const auto xdg = juce::SystemStats::getEnvironmentVariable ("XDG_CONFIG_HOME", {});
        const auto config = juce::File::isAbsolutePath (xdg)
                                ? juce::File (xdg)
                                : juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile (".config");
        return config.getChildFile (o.folderName).getChildFile (name + o.filenameSuffix);
       #else
        return o.getDefaultFile();
       #endif
    }

    // Only the preferences' own keys: on Windows the old file also holds the application's.
    void takeFrom (const juce::File& old, const juce::PropertiesFile::Options& o)
    {
        if (!old.existsAsFile())
            return;
        const juce::PropertiesFile before (old, o);
        for (const auto* key : { "theme", "disc_light", "meter_face", "strobe_speed", "tolerance_cents",
                                 "reduce_motion", "show_partials", "show_measurement", "show_settings",
                                 "language", "note_names" })
            if (before.containsKey (key))
                file->setValue (key, before.getValue (key));
        file->saveIfNeeded();
    }

    void set (const juce::String& key, const juce::var& value)
    {
        if (file->getValue (key) == value.toString())
            return;
        file->setValue (key, value);
        changed.set (key, value.toString());
        sendChangeMessage();
    }

    std::unique_ptr<juce::PropertiesFile> file;
    juce::StringPairArray changed { false }; // set here and not saved yet
    juce::Time written;                      // the file's date when last read or saved here
    juce::InterProcessLock lock { "diapason-preferences" };
};
