// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_core/juce_core.h>

#include <optional>

// The interface's language and the conventions that go with it.
//
// Every text on the panel and every text a screen reader gets goes through JUCE's TRANS with the
// English as its key. Each other language is one file in plugin/lang, named by its ISO 639-1 code
// (es.txt), embedded at build time: adding a language is adding a file. A file is JUCE's
// translation format, and besides the translations it gives three facts about its language:
//   "@name" = "Español"      its own name, for the language menu
//   "@notes" = "solfege"     how notes are named by default: letters, solfege or german
//   "@decimal" = ","         the decimal separator
// A text missing from a file shows in English.
//
// The mapping is JUCE's global one, which is this plugin's own (JUCE is linked into it): every
// instance in a process shows the same language, as they share the preferences. Message thread only.
namespace diapason::lang
{
// How note names are written. Letters: C C# D, octave 4 holds the A at 440 (scientific). Solfège:
// Do Do# Re, with the octave numbered as in Spain, France and Italy (the A at 440 is La3). German:
// letters with H for B and B for A#, sharps as -is (Cis), octave numbered as letters.
enum class Naming { letters = 0, solfege = 1, german = 2 };

struct Available
{
    juce::String code; // "" for English, the source language
    juce::String name; // in the language itself
};

// English first, then the embedded languages in the order of their codes.
const std::vector<Available>& available();

// The code of the system's interface language if there is a file for it, else "" (English).
juce::String systemLanguage();

// Loads the language with this code ("" for English, unknown codes fall back to English). Returns
// whether the language changed.
bool apply (const juce::String& code);

// The naming the current language uses by default.
Naming defaultNaming();

// A number with this many decimals, with the current language's separator (no grouping).
juce::String number (double value, int decimals);
// A number typed in a field, with or without its unit: either separator is taken, and the minus
// sign as well as the hyphen. Nothing if the text is not a number.
std::optional<double> parse (const juce::String& text, const juce::String& unit);

// "A4", "La3", "Cis4"
juce::String noteName (int midi, Naming);
// The name as a screen reader should say it: "A sharp 4", "La sostenido 3" (German as written).
juce::String spokenNoteName (int midi, Naming);
} // namespace diapason::lang
