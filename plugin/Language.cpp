// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Language.h"

#include "DiapasonLang.h" // juce_add_binary_data: every file in plugin/lang

#include <algorithm>
#include <cmath>

namespace diapason::lang
{
namespace
{
struct Entry
{
    juce::String code, name, notes, decimal;
    juce::String text; // the file, loaded when applied
};

const std::vector<Entry>& entries()
{
    static const std::vector<Entry> list = [] {
        std::vector<Entry> v;
        v.push_back ({ {}, "English", "letters", ".", {} });
        for (int k = 0; k < DiapasonLang::namedResourceListSize; ++k)
        {
            const juce::String file (DiapasonLang::originalFilenames[k]);
            if (!file.endsWithIgnoreCase (".txt"))
                continue;
            int size = 0;
            const char* data = DiapasonLang::getNamedResource (DiapasonLang::namedResourceList[k], size);
            if (data == nullptr)
                continue;
            Entry e;
            e.code = file.upToLastOccurrenceOf (".", false, false).toLowerCase();
            e.text = juce::String::fromUTF8 (data, size);
            const juce::LocalisedStrings strings (e.text, false);
            e.name = strings.translate ("@name", e.code);
            e.notes = strings.translate ("@notes", "letters");
            e.decimal = strings.translate ("@decimal", ".");
            v.push_back (std::move (e));
        }
        std::sort (v.begin() + 1, v.end(), [] (const Entry& a, const Entry& b) { return a.code < b.code; });
        return v;
    }();
    return list;
}

const Entry* find (const juce::String& code)
{
    for (const auto& e : entries())
        if (e.code == code)
            return &e;
    return nullptr;
}

const Entry* appliedEntry = nullptr;

const Entry& entry()
{
    return appliedEntry != nullptr ? *appliedEntry : entries().front();
}

// "ll", "ll-CC" or "ll_CC" to "ll"
juce::String languagePart (const juce::String& tag)
{
    return tag.upToFirstOccurrenceOf ("-", false, false).upToFirstOccurrenceOf ("_", false, false).trim().toLowerCase();
}

const char* const kLetters[] { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
const char* const kSolfege[] { "Do", "Do#", "Re", "Re#", "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "La#", "Si" };
const char* const kGerman[] { "C", "Cis", "D", "Dis", "E", "F", "Fis", "G", "Gis", "A", "B", "H" };

int pitchClass (int midi) { return ((midi % 12) + 12) % 12; }
int octave (int midi, Naming n)
{
    // floor division: MIDI 0 is C-1
    const int o = (midi >= 0 ? midi / 12 : (midi - 11) / 12) - 1;
    return n == Naming::solfege ? o - 1 : o;
}
} // namespace

const std::vector<Available>& available()
{
    static const std::vector<Available> list = [] {
        std::vector<Available> v;
        for (const auto& e : entries())
            v.push_back ({ e.code, e.name });
        return v;
    }();
    return list;
}

juce::String systemLanguage()
{
    const auto code = languagePart (juce::SystemStats::getDisplayLanguage());
    return find (code) != nullptr ? code : juce::String();
}

bool apply (const juce::String& code)
{
    const Entry* e = find (code);
    if (e == nullptr)
        e = &entries().front();
    if (appliedEntry == e)
        return false;
    appliedEntry = e;
    juce::LocalisedStrings::setCurrentMappings (e->code.isEmpty() ? nullptr : new juce::LocalisedStrings (e->text, false));
    return true;
}

Naming defaultNaming()
{
    const auto& n = entry().notes;
    if (n == "solfege")
        return Naming::solfege;
    if (n == "german")
        return Naming::german;
    return Naming::letters;
}

juce::String number (double value, int decimals)
{
    // juce::String (double, 0) means "as many decimals as needed", not none
    const juce::String s = decimals <= 0 ? juce::String (juce::roundToInt (value)) : juce::String (value, decimals);
    const auto& sep = entry().decimal;
    return sep == "." ? s : s.replace (".", sep);
}

std::optional<double> parse (const juce::String& text, const juce::String& unit)
{
    auto t = text.replace (juce::String (juce::CharPointer_UTF8 ("\xe2\x88\x92")), "-").replace (",", ".").trim();
    if (t.endsWithIgnoreCase (unit))
        t = t.dropLastCharacters (unit.length()).trimEnd();
    const auto digits = t.startsWithChar ('-') || t.startsWithChar ('+') ? t.substring (1).trimStart() : t;
    if (!digits.containsAnyOf ("0123456789") || !digits.containsOnly ("0123456789.")
        || digits.indexOfChar ('.') != digits.lastIndexOfChar ('.'))
        return {};
    return t.startsWithChar ('-') ? -digits.getDoubleValue() : digits.getDoubleValue();
}

juce::String noteName (int midi, Naming n)
{
    const auto* names = n == Naming::solfege ? kSolfege : n == Naming::german ? kGerman : kLetters;
    return juce::String (names[pitchClass (midi)]) + juce::String (octave (midi, n));
}

juce::String spokenNoteName (int midi, Naming n)
{
    if (n == Naming::german)
        return noteName (midi, n);
    const auto* names = n == Naming::solfege ? kSolfege : kLetters;
    const juce::String written (names[pitchClass (midi)]);
    const auto natural = written.trimCharactersAtEnd ("#");
    const auto base = written.endsWithChar ('#') ? TRANS ("%1 sharp").replace ("%1", natural) : natural;
    return base + " " + juce::String (octave (midi, n));
}
} // namespace diapason::lang
