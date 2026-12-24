// SPDX-License-Identifier: AGPL-3.0-or-later
// Checks of the analyzer against synthetic signals with a known answer, fed as the plugin feeds it:
// a frame every 20 ms.
#include "diapason/analyzer.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <random>
#include <vector>

namespace
{
constexpr double kPi = 3.14159265358979323846;
int failures = 0;

void check (bool ok, const char* what, double got, double want)
{
    std::printf ("%s  %-62s got %.6g  want %.6g\n", ok ? "ok  " : "FAIL", what, got, want);
    if (!ok)
        ++failures;
}

double centsBetween (double f, double ref) { return 1200.0 * std::log2 (f / ref); }
double noteHz (int midi, double a4) { return a4 * std::pow (2.0, (midi - 69) / 12.0); }

using Signal = std::function<double (double)>; // time in seconds to amplitude

// Partials of amplitude 0.3 / n, stretched by the inharmonicity b, up to 0.45 of the sample rate.
Signal tone (double f1, int count, double fs, double b = 0.0)
{
    return [=] (double t) {
        double v = 0.0;
        for (int n = 1; n <= count; ++n)
        {
            const double f = n * f1 * std::sqrt ((1.0 + b * n * n) / (1.0 + b));
            if (f < 0.45 * fs)
                v += 0.3 / n * std::sin (2.0 * kPi * f * t + 0.3 * n);
        }
        return v;
    };
}

// An analyzer with its own clock: feed() goes on where the last one stopped.
struct Listener
{
    diapason::Analyzer analyzer;
    double fs;
    long long at = 0;
    std::mt19937 rng { 1 };

    Listener (double sample_rate, double a4) : fs (sample_rate)
    {
        diapason::Config c;
        c.sample_rate = sample_rate;
        c.a4_hz = a4;
        analyzer.prepare (c);
    }

    // `each` is called with every frame.
    void feed (const Signal& signal, double seconds, double noise_rms = 0.0,
               const std::function<void (const diapason::Frame&)>& each = {})
    {
        std::normal_distribution<double> gauss (0.0, 1.0);
        std::vector<float> block (static_cast<size_t> (0.02 * fs));
        for (int k = 0; k < static_cast<int> (std::lround (seconds / 0.02)); ++k)
        {
            for (auto& s : block)
            {
                s = static_cast<float> (signal (static_cast<double> (at) / fs) + noise_rms * gauss (rng));
                ++at;
            }
            analyzer.push (block.data(), static_cast<int> (block.size()));
            const auto& frame = analyzer.analyze();
            if (each)
                each (frame);
        }
    }

    const diapason::Frame& last() { return analyzer.analyze(); }
};

// Feeds a steady tone and checks the note and its error.
void checkNote (double fs, double a4, int midi, double cents, int partials)
{
    const double f = noteHz (midi, a4) * std::pow (2.0, cents / 1200.0);
    Listener l (fs, a4);
    l.feed (tone (f, partials, fs), 0.7);
    const auto& frame = l.last();
    char what[96];
    std::snprintf (what, sizeof what, "%.1f kHz, A4 %.0f, MIDI %d %+.0f c: note", fs / 1000.0, a4, midi, cents);
    check (frame.has_note && frame.note.midi == midi, what, frame.has_note ? frame.note.midi : -1, midi);
    if (!frame.has_note)
        return;
    std::snprintf (what, sizeof what, "%.1f kHz, A4 %.0f, MIDI %d %+.0f c: cents", fs / 1000.0, a4, midi, cents);
    check (std::abs (centsBetween (frame.note.f0_hz, f)) < 0.001, what, frame.note.cents, cents);
}
} // namespace

int main()
{
    // the piano's keys, every one, and the whole range at other rates and references
    for (int midi = 21; midi <= 108; ++midi)
        checkNote (48000.0, 440.0, midi, midi % 2 == 0 ? 7.0 : -13.0, 8);
    for (const double fs : { 44100.0, 96000.0, 192000.0 })
        for (const int midi : { 21, 45, 69, 93, 108 })
            checkNote (fs, 440.0, midi, 5.0, 8);
    for (const double a4 : { 400.0, 442.0, 480.0 })
        for (const int midi : { 21, 69, 108 })
            checkNote (48000.0, a4, midi, 30.0, 8);

    {
        // a stiff string: partial 1 is the pitch, and B comes out as it was put in
        const double f = noteHz (48, 440.0), b = 0.0004;
        Listener l (48000.0, 440.0);
        l.feed (tone (f, 8, 48000.0, b), 0.7);
        const auto& r = l.last().note;
        check (std::abs (r.cents) < 0.001, "C3, B = 0.0004: cents of the first partial", r.cents, 0.0);
        check (r.has_b && std::abs (r.inharmonicity_b - b) < 1e-6, "C3, B = 0.0004: B", r.inharmonicity_b, b);
    }

    {
        // vibrato of 5.5 Hz and 30 cents about A4 + 3 cents: the centre, the rate and the depth
        const double centre = 440.0 * std::pow (2.0, 3.0 / 1200.0);
        double phase = 0.0;
        Listener l (48000.0, 440.0);
        const Signal s = [&] (double t) {
            phase += 2.0 * kPi * centre * std::pow (2.0, 30.0 * std::sin (2.0 * kPi * 5.5 * t) / 1200.0) / 48000.0;
            return 0.3 * std::sin (phase) + 0.15 * std::sin (2.0 * phase) + 0.1 * std::sin (3.0 * phase);
        };
        l.feed (s, 1.2);
        const auto& r = l.last().note;
        check (r.vibrato, "vibrato: detected", r.vibrato, 1.0);
        check (std::abs (r.cents - 3.0) < 0.5, "vibrato: centre (c)", r.cents, 3.0);
        check (std::abs (r.vibrato_rate_hz - 5.5) < 0.1, "vibrato: rate (Hz)", r.vibrato_rate_hz, 5.5);
        check (std::abs (r.vibrato_depth_cents - 30.0) < 1.5, "vibrato: depth (c)", r.vibrato_depth_cents, 30.0);
    }

    {
        // noise 20 dB under the tone: the uncertainty given covers the error, and is not idle
        Listener l (48000.0, 440.0);
        int readings = 0, covered = 0;
        double worst_sd = 0.0;
        l.feed (tone (220.0, 6, 48000.0), 0.6, 0.025);
        l.feed (tone (220.0, 6, 48000.0), 4.0, 0.025, [&] (const diapason::Frame& frame) {
            if (!frame.has_note)
                return;
            ++readings;
            covered += std::abs (centsBetween (frame.note.f0_hz, 220.0)) <= 2.0 * frame.note.uncertainty_cents;
            worst_sd = std::max (worst_sd, frame.note.uncertainty_cents);
        });
        check (readings == 200, "noise at -20 dB: a reading every frame", readings, 200);
        check (covered >= 0.85 * readings, "noise at -20 dB: errors within 2 sigma", covered, 0.95 * readings);
        check (worst_sd > 0.0 && worst_sd < 1.0, "noise at -20 dB: uncertainty (c)", worst_sd, 0.1);
    }

    {
        // nothing to tune: silence and noise alone
        int notes = 0;
        const auto count = [&] (const diapason::Frame& frame) { notes += frame.has_note; };
        Listener silence (48000.0, 440.0);
        silence.feed ([] (double) { return 0.0; }, 1.0, 0.0, count);
        check (notes == 0, "silence: no note", notes, 0);
        Listener noise (48000.0, 440.0);
        noise.feed ([] (double) { return 0.0; }, 2.0, 0.1, count);
        check (notes == 0, "noise alone: no note", notes, 0);
    }

    {
        // A4 and the clock changed on every frame while the note sounds: it is never lost, and it
        // ends where an analyzer prepared with the last values has it
        const double fs = 48000.0;
        const Signal s = tone (440.0, 6, fs);
        Listener l (fs, 440.0);
        l.feed (s, 20.0);
        int lost = 0;
        double a4 = 440.0, ppm = 0.0;
        for (int k = 0; k < 100; ++k)
        {
            a4 += 0.05;
            ppm += 10.0;
            l.analyzer.retune (fs * (1.0 + ppm / 1e6), a4);
            l.feed (s, 0.02);
            lost += !l.last().has_note;
        }
        check (lost == 0, "A4 and clock moving: frames without the note", lost, 0);
        const double want = centsBetween (440.0 * (1.0 + ppm / 1e6), a4);
        check (std::abs (l.last().note.cents - want) < 0.001, "A4 and clock moving: cents at the end", l.last().note.cents, want);
        l.feed (tone (330.0, 6, fs), 0.7);
        const double e4 = 330.0 * (1.0 + ppm / 1e6);
        check (std::abs (centsBetween (l.last().note.f0_hz, e4)) < 0.001, "A4 and clock moved: the next note (Hz)",
               l.last().note.f0_hz, e4);
    }

    std::printf ("\n%s: %d failure(s)\n", failures == 0 ? "PASS" : "FAIL", failures);
    return failures == 0 ? 0 : 1;
}
