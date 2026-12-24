// SPDX-License-Identifier: AGPL-3.0-or-later
// diapason strobe: the phase of each partial against a reference, for the strobe display.
// No JUCE dependency. The movement on screen is the real phase of the signal, not an
// animation of the measured number: vibrato, attacks and inharmonicity show as they are.
#pragma once

#include <array>
#include <vector>

namespace diapason
{

inline constexpr int kStrobeBands = 6;

struct StrobeBand
{
    double phase = 0.0;    // unwrapped phase of partial n against n * f_ref, radians; grows when sharp
    double phase_sd = 0.0; // estimated standard deviation of that phase, radians
    double level = 0.0;    // amplitude of the partial (1 = full-scale sine)
};

struct StrobeState
{
    bool active = false;           // a reference is set
    double f_ref = 0.0;            // reference fundamental, physical Hz
    unsigned long long epoch = 0;  // increments every time the reference changes
    double t_s = 0.0;              // physical time of the newest sample since prepare()
    std::array<StrobeBand, kStrobeBands> bands{};
};

// Per band: the signal is mixed with exp(-i 2 pi n f_ref t), averaged over one reference period
// (a comb with zeros at the other partials) and smoothed by two one-pole stages of two periods.
// The phase is unwrapped every eighth of a period, so a 30 Hz display never aliases it.
// prepare() allocates; setReference(), push() and state() never do.
class Strobe
{
public:
    // sample_rate: physical rate (nominal * (1 + clock_ppm / 1e6)); f_min_hz: lowest reference.
    void prepare (double sample_rate, double f_min_hz);
    void reset();
    // Corrects the sample rate given to prepare(); the bands start again on the same reference.
    void setSampleRate (double sample_rate);
    // 0 or less: no reference. A partial at or over half the sample rate has no band: its phase_sd
    // says it cannot be trusted. A different value restarts every band (epoch + 1).
    void setReference (double f_ref_hz);
    double reference() const { return f_ref_; }
    void push (const float* samples, int count);
    const StrobeState& state();

private:
    void restart();
    void resync();

    double fs_ = 48000.0;
    int cap_ = 0;       // ring capacity per band: the longest period
    int period_ = 1;    // samples in one reference period
    int pos_ = 0;
    int step_ = 1;      // unwrap every step_ samples
    int since_ = 0;
    int bands_ = 0;     // bands under half the sample rate: the first bands_ are measured
    long long count_ = 0; // samples since the reference was set
    long long total_ = 0; // samples since prepare()
    double f_ref_ = 0.0;
    double a_ = 0.0;      // one-pole coefficient
    double noise_gain_ = 1.0;

    std::vector<double> ring_; // kStrobeBands * cap_ * 2 (re, im)
    std::array<double, kStrobeBands> osc_re_{}, osc_im_{}, rot_re_{}, rot_im_{};
    std::array<double, kStrobeBands> sum_re_{}, sum_im_{};
    std::array<double, kStrobeBands> l1_re_{}, l1_im_{}, l2_re_{}, l2_im_{}, p1_{}, p2_{};
    std::array<double, kStrobeBands> last_arg_{};
    StrobeState state_;
};

} // namespace diapason
