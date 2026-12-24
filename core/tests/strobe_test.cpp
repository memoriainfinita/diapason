// SPDX-License-Identifier: AGPL-3.0-or-later
// Checks of the strobe phase engine against synthetic signals with a known answer.
#include "diapason/strobe.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <random>
#include <vector>

namespace
{
constexpr double kPi = 3.14159265358979323846;
constexpr double kFs = 48000.0;
int failures = 0;

void check (bool ok, const char* what, double got, double want)
{
    std::printf ("%s  %-58s got %.6g  want %.6g\n", ok ? "ok  " : "FAIL", what, got, want);
    if (!ok)
        ++failures;
}

struct Partial
{
    int n;
    double f, amp, phase;
};

// Pushes `seconds` of the sum of the partials, continuing from sample `start`.
long long feed (diapason::Strobe& s, const std::vector<Partial>& parts, double seconds, long long start,
                double noise_rms = 0.0, unsigned seed = 1)
{
    const int count = static_cast<int> (seconds * kFs);
    std::vector<float> buf (static_cast<size_t> (count));
    std::mt19937 rng (seed + static_cast<unsigned> (start));
    std::normal_distribution<double> gauss (0.0, noise_rms);
    for (int k = 0; k < count; ++k)
    {
        const double t = static_cast<double> (start + k) / kFs;
        double v = 0.0;
        for (const auto& p : parts)
            v += p.amp * std::sin (2.0 * kPi * p.f * t + p.phase);
        if (noise_rms > 0.0)
            v += gauss (rng);
        buf[static_cast<size_t> (k)] = static_cast<float> (v);
    }
    s.push (buf.data(), count);
    return start + count;
}

std::vector<Partial> harmonic (double f, int count)
{
    std::vector<Partial> parts;
    for (int n = 1; n <= count; ++n)
        parts.push_back ({ n, n * f, 0.5 / n, 0.3 * n });
    return parts;
}

double cents (double c) { return std::pow (2.0, c / 1200.0); }

// Phase advance of every band over `seconds`, after a settling second.
std::array<double, diapason::kStrobeBands> advance (diapason::Strobe& s, const std::vector<Partial>& parts,
                                                     double seconds, double noise_rms = 0.0)
{
    long long t = feed (s, parts, 1.0, 0, noise_rms);
    std::array<double, diapason::kStrobeBands> a{};
    const auto& s0 = s.state();
    for (int b = 0; b < diapason::kStrobeBands; ++b)
        a[static_cast<size_t> (b)] = s0.bands[static_cast<size_t> (b)].phase;
    feed (s, parts, seconds, t, noise_rms);
    const auto& s1 = s.state();
    for (int b = 0; b < diapason::kStrobeBands; ++b)
        a[static_cast<size_t> (b)] = s1.bands[static_cast<size_t> (b)].phase - a[static_cast<size_t> (b)];
    return a;
}
} // namespace

int main()
{
    using diapason::Strobe;

    {
        // In tune: every band holds still and is reliable.
        Strobe s;
        s.prepare (kFs, 20.0);
        s.setReference (440.0);
        const auto d = advance (s, harmonic (440.0, 6), 3.0);
        for (int b = 0; b < diapason::kStrobeBands; ++b)
        {
            char what[96];
            std::snprintf (what, sizeof what, "A4 in tune: band %d still over 3 s (rad)", b + 1);
            check (std::abs (d[static_cast<size_t> (b)]) < 1e-3, what, d[static_cast<size_t> (b)], 0.0);
        }
        const auto& st = s.state();
        for (int b = 0; b < diapason::kStrobeBands; ++b)
        {
            char what[96];
            std::snprintf (what, sizeof what, "A4 in tune: band %d level", b + 1);
            const double want = 0.5 / (b + 1);
            check (std::abs (st.bands[static_cast<size_t> (b)].level / want - 1.0) < 0.02, what,
                   st.bands[static_cast<size_t> (b)].level, want);
            std::snprintf (what, sizeof what, "A4 in tune: band %d phase sd small (rad)", b + 1);
            check (st.bands[static_cast<size_t> (b)].phase_sd < 0.01, what, st.bands[static_cast<size_t> (b)].phase_sd, 0.0);
        }
    }

    for (const double c : { 1.0, -1.0, 0.1 })
    {
        // Detuned: band n turns at 2 pi n (f - f_ref), in the right direction.
        Strobe s;
        s.prepare (kFs, 20.0);
        s.setReference (440.0);
        const double f = 440.0 * cents (c);
        const auto d = advance (s, harmonic (f, 6), 4.0);
        for (int b = 0; b < diapason::kStrobeBands; ++b)
        {
            const double want = 2.0 * kPi * (b + 1) * (f - 440.0) * 4.0;
            char what[96];
            std::snprintf (what, sizeof what, "A4 %+.1f c: band %d phase over 4 s (rad)", c, b + 1);
            check (std::abs (d[static_cast<size_t> (b)] - want) < 0.01 * std::abs (want) + 2e-3, what,
                   d[static_cast<size_t> (b)], want);
        }
    }

    {
        // Far out on a high note: band 1 still has magnitude, a trustworthy phase, and the right speed.
        Strobe s;
        s.prepare (kFs, 20.0);
        const double ref = 440.0 * std::pow (2.0, 27.0 / 12.0); // C7
        s.setReference (ref);
        const double f = ref * cents (50.0);
        const auto d = advance (s, { { 1, f, 0.5, 0.0 } }, 2.0);
        const auto& st = s.state();
        check (st.bands[0].level > 0.25, "C7 +50 c: band 1 level", st.bands[0].level, 0.5);
        check (st.bands[0].phase_sd < 0.4, "C7 +50 c: band 1 phase sd below dim (rad)", st.bands[0].phase_sd, 0.0);
        const double want = 2.0 * kPi * (f - ref) * 2.0;
        check (std::abs (d[0] - want) < 0.01 * want, "C7 +50 c: band 1 phase over 2 s (rad)", d[0], want);
    }

    {
        // A pure tone leaves the other bands empty; one partial alone does not leak into its neighbours.
        Strobe s;
        s.prepare (kFs, 20.0);
        s.setReference (440.0);
        advance (s, { { 1, 440.0, 0.5, 0.0 } }, 1.0);
        const auto& st = s.state();
        for (int b = 1; b < diapason::kStrobeBands; ++b)
        {
            char what[96];
            std::snprintf (what, sizeof what, "A4 pure: band %d level", b + 1);
            check (st.bands[static_cast<size_t> (b)].level < 1e-3, what, st.bands[static_cast<size_t> (b)].level, 0.0);
        }
        Strobe s3;
        s3.prepare (kFs, 20.0);
        s3.setReference (110.0);
        advance (s3, { { 3, 330.0, 0.5, 0.0 } }, 1.0);
        const auto& st3 = s3.state();
        for (int b : { 0, 1, 3, 4, 5 })
        {
            char what[96];
            std::snprintf (what, sizeof what, "A2, partial 3 only: band %d level", b + 1);
            check (st3.bands[static_cast<size_t> (b)].level < 1e-3, what, st3.bands[static_cast<size_t> (b)].level, 0.0);
        }
        check (std::abs (st3.bands[2].level / 0.5 - 1.0) < 0.02, "A2, partial 3 only: band 3 level", st3.bands[2].level, 0.5);
    }

    {
        // Inharmonic string: band n turns at n * f1 * sqrt(1 + B n^2) - n * f_ref.
        Strobe s;
        s.prepare (kFs, 20.0);
        const double ref = 440.0 * std::pow (2.0, -21.0 / 12.0); // C3
        s.setReference (ref);
        const double b_coef = 0.0004;
        std::vector<Partial> parts;
        for (int n = 1; n <= 6; ++n)
            parts.push_back ({ n, n * ref * std::sqrt (1.0 + b_coef * n * n) / std::sqrt (1.0 + b_coef), 0.4 / n, 0.1 * n });
        const auto d = advance (s, parts, 3.0);
        for (int b = 0; b < diapason::kStrobeBands; ++b)
        {
            const double want = 2.0 * kPi * (parts[static_cast<size_t> (b)].f - (b + 1) * ref) * 3.0;
            char what[96];
            std::snprintf (what, sizeof what, "C3 B=0.0004: band %d phase over 3 s (rad)", b + 1);
            check (std::abs (d[static_cast<size_t> (b)] - want) < 0.01 * std::abs (want) + 2e-3, what,
                   d[static_cast<size_t> (b)], want);
        }
    }

    {
        // Changing the reference restarts the bands and bumps the epoch.
        Strobe s;
        s.prepare (kFs, 20.0);
        s.setReference (440.0);
        long long t = feed (s, harmonic (440.0, 3), 0.5, 0);
        const auto epoch = s.state().epoch;
        const double g4 = 440.0 * std::pow (2.0, -2.0 / 12.0);
        s.setReference (g4);
        check (s.state().epoch == epoch + 1, "reference change: epoch + 1", static_cast<double> (s.state().epoch),
               static_cast<double> (epoch + 1));
        t = feed (s, harmonic (g4, 3), 1.0, t);
        const double p0 = s.state().bands[0].phase;
        feed (s, harmonic (g4, 3), 2.0, t);
        const double drift = s.state().bands[0].phase - p0;
        check (std::abs (drift) < 1e-3, "reference change: new note in tune holds still (rad)", drift, 0.0);
        s.setReference (g4);
        check (s.state().epoch == epoch + 1, "same reference again: no restart", static_cast<double> (s.state().epoch),
               static_cast<double> (epoch + 1));
    }

    {
        // The top of a piano at 44.1 kHz: only the partials under half the rate have a band, and
        // those turn as they should.
        constexpr double fs = 44100.0;
        const double ref = 440.0 * std::pow (2.0, 39.0 / 12.0), f = ref * cents (5.0); // C8
        Strobe s;
        s.prepare (fs, 20.0);
        s.setReference (ref);
        check (s.state().active, "C8 at 44.1 kHz: active", s.state().active, 1.0);
        double before = 0.0;
        std::vector<float> buf (static_cast<size_t> (fs));
        for (int second = 0; second < 3; ++second)
        {
            for (size_t k = 0; k < buf.size(); ++k)
            {
                const double t = second + static_cast<double> (k) / fs;
                buf[k] = static_cast<float> (0.5 * std::sin (2.0 * kPi * f * t) + 0.2 * std::sin (4.0 * kPi * f * t));
            }
            if (second == 1)
                before = s.state().bands[0].phase;
            s.push (buf.data(), static_cast<int> (buf.size()));
        }
        const auto& st = s.state();
        const double want = 2.0 * kPi * (f - ref) * 2.0;
        check (std::abs (st.bands[0].phase - before - want) < 0.01 * want, "C8 +5 c at 44.1 kHz: band 1 phase over 2 s (rad)",
               st.bands[0].phase - before, want);
        check (st.bands[1].phase_sd < 0.16, "C8 +5 c at 44.1 kHz: band 2 trusted (rad)", st.bands[1].phase_sd, 0.0);
        check (st.bands[5].phase_sd > 1.0, "C8 at 44.1 kHz: band 6 has nothing to trust (rad)", st.bands[5].phase_sd, 10.0);
    }

    {
        // Noise: the reported phase sd grows with it and stays near the real scatter of the phase.
        Strobe clean, noisy;
        for (auto* s : { &clean, &noisy })
        {
            s->prepare (kFs, 20.0);
            s->setReference (440.0);
        }
        advance (clean, { { 1, 440.0, 0.5, 0.0 } }, 1.0);
        const double sd_clean = clean.state().bands[0].phase_sd;

        // 0 dB SNR over the whole band: noise rms equal to the tone's rms.
        const double noise = 0.5 / std::sqrt (2.0);
        long long t = feed (noisy, { { 1, 440.0, 0.5, 0.0 } }, 1.0, 0, noise);
        double sum = 0.0, sum2 = 0.0, reported = 0.0;
        const int reads = 400;
        for (int k = 0; k < reads; ++k)
        {
            t = feed (noisy, { { 1, 440.0, 0.5, 0.0 } }, 0.02, t, noise, 7);
            const auto& st = noisy.state();
            sum += st.bands[0].phase;
            sum2 += st.bands[0].phase * st.bands[0].phase;
            reported += st.bands[0].phase_sd;
        }
        const double mean = sum / reads;
        const double scatter = std::sqrt (std::max (0.0, sum2 / reads - mean * mean));
        reported /= reads;
        check (reported > 10.0 * sd_clean, "0 dB SNR: sd grows against the clean tone", reported, sd_clean);
        check (reported > 0.5 * scatter && reported < 2.0 * scatter, "0 dB SNR: reported sd near the real scatter (rad)",
               reported, scatter);
    }

    std::printf ("\n%s: %d failure(s)\n", failures == 0 ? "PASS" : "FAIL", failures);
    return failures == 0 ? 0 : 1;
}
