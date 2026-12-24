// SPDX-License-Identifier: AGPL-3.0-or-later
#include "diapason/strobe.h"

#include <algorithm>
#include <cmath>

namespace diapason
{

namespace
{
constexpr double kPi = 3.14159265358979323846;
constexpr double kTwoPi = 2.0 * kPi;
constexpr double kSmoothingPeriods = 2.0; // time constant of each one-pole stage, in reference periods
constexpr double kUnreliable = 10.0;      // phase sd reported while there is nothing to trust
constexpr double kLevelFloor = 1e-4;      // -80 dBFS: below it a band has no usable phase
} // namespace

void Strobe::prepare (double sample_rate, double f_min_hz)
{
    fs_ = sample_rate > 0.0 ? sample_rate : 48000.0;
    const double f_min = f_min_hz > 0.0 ? f_min_hz : 20.0;
    cap_ = static_cast<int> (std::ceil (fs_ / f_min)) + 1;
    ring_.assign (static_cast<size_t> (kStrobeBands) * static_cast<size_t> (cap_) * 2, 0.0);
    f_ref_ = 0.0;
    total_ = 0;
    state_ = {};
    restart();
}

void Strobe::reset()
{
    total_ = 0;
    const double f = f_ref_;
    f_ref_ = 0.0;
    setReference (f);
    if (f <= 0.0)
        restart();
}

void Strobe::setSampleRate (double sample_rate)
{
    if (!(sample_rate > 0.0) || sample_rate == fs_)
        return;
    fs_ = sample_rate;
    const double f = f_ref_;
    f_ref_ = 0.0;
    setReference (f);
}

void Strobe::setReference (double f_ref_hz)
{
    double f = f_ref_hz;
    if (!(f > 0.0) || fs_ / f > static_cast<double> (cap_ - 1) || f >= 0.5 * fs_)
        f = 0.0;
    if (f == f_ref_)
        return;
    f_ref_ = f;
    ++state_.epoch;
    restart();
}

void Strobe::restart()
{
    std::fill (ring_.begin(), ring_.end(), 0.0);
    pos_ = 0;
    since_ = 0;
    count_ = 0;
    sum_re_.fill (0.0);
    sum_im_.fill (0.0);
    l1_re_.fill (0.0);
    l1_im_.fill (0.0);
    l2_re_.fill (0.0);
    l2_im_.fill (0.0);
    p1_.fill (0.0);
    p2_.fill (0.0);
    last_arg_.fill (0.0);
    for (auto& b : state_.bands)
        b = {};
    state_.active = f_ref_ > 0.0;
    state_.f_ref = f_ref_;

    bands_ = 0;
    if (f_ref_ <= 0.0)
    {
        period_ = 1;
        step_ = 1;
        a_ = 0.0;
        noise_gain_ = 1.0;
        return;
    }

    while (bands_ < kStrobeBands && (bands_ + 1) * f_ref_ < 0.5 * fs_)
        ++bands_;
    period_ = std::clamp (static_cast<int> (std::lround (fs_ / f_ref_)), 1, cap_ - 1);
    step_ = std::max (1, period_ / 8);
    const double tau = kSmoothingPeriods / f_ref_;
    a_ = 1.0 - std::exp (-1.0 / (tau * fs_));
    // Two cascaded one-poles have a noise bandwidth of 1/(4 tau) (two-sided); the box before them
    // has f_ref. Their ratio is how much of the box output's variance reaches the smoothed phasor.
    noise_gain_ = std::min (1.0, 1.0 / (4.0 * tau * f_ref_));
    for (int b = 0; b < kStrobeBands; ++b)
    {
        const double w = kTwoPi * (b + 1) * f_ref_ / fs_;
        rot_re_[static_cast<size_t> (b)] = std::cos (w);
        rot_im_[static_cast<size_t> (b)] = -std::sin (w);
    }
    resync();
}

// The oscillators are recomputed from the sample count once per period, so rounding never
// accumulates: an in-tune signal keeps a constant phase however long it plays. The box sums are
// recomputed from the ring at the same time for the same reason.
void Strobe::resync()
{
    const double cycles_per_sample = f_ref_ / fs_;
    for (int b = 0; b < bands_; ++b)
    {
        const auto i = static_cast<size_t> (b);
        const double cycles = static_cast<double> (b + 1) * cycles_per_sample * static_cast<double> (count_);
        const double theta = kTwoPi * (cycles - std::floor (cycles));
        osc_re_[i] = std::cos (theta);
        osc_im_[i] = -std::sin (theta);

        const double* r = ring_.data() + static_cast<size_t> (b) * static_cast<size_t> (cap_) * 2;
        double sr = 0.0, si = 0.0;
        for (int k = 0; k < period_; ++k)
        {
            sr += r[2 * k];
            si += r[2 * k + 1];
        }
        sum_re_[i] = sr;
        sum_im_[i] = si;
    }
}

void Strobe::push (const float* samples, int count)
{
    if (count <= 0)
        return;
    if (f_ref_ <= 0.0)
    {
        total_ += count;
        state_.t_s = static_cast<double> (total_) / fs_;
        return;
    }

    const double inv = 1.0 / period_;
    const double a = a_;
    for (int k = 0; k < count; ++k)
    {
        const double v = samples[k];
        for (int b = 0; b < bands_; ++b)
        {
            const auto i = static_cast<size_t> (b);
            const double mr = v * osc_re_[i];
            const double mi = v * osc_im_[i];
            double* r = ring_.data() + (static_cast<size_t> (b) * static_cast<size_t> (cap_) + static_cast<size_t> (pos_)) * 2;
            sum_re_[i] += mr - r[0];
            sum_im_[i] += mi - r[1];
            r[0] = mr;
            r[1] = mi;

            const double yr = sum_re_[i] * inv;
            const double yi = sum_im_[i] * inv;
            l1_re_[i] += a * (yr - l1_re_[i]);
            l1_im_[i] += a * (yi - l1_im_[i]);
            l2_re_[i] += a * (l1_re_[i] - l2_re_[i]);
            l2_im_[i] += a * (l1_im_[i] - l2_im_[i]);
            const double pw = yr * yr + yi * yi;
            p1_[i] += a * (pw - p1_[i]);
            p2_[i] += a * (p1_[i] - p2_[i]);

            const double nr = osc_re_[i] * rot_re_[i] - osc_im_[i] * rot_im_[i];
            const double ni = osc_re_[i] * rot_im_[i] + osc_im_[i] * rot_re_[i];
            osc_re_[i] = nr;
            osc_im_[i] = ni;
        }

        ++count_;
        ++total_;
        if (++pos_ == period_)
        {
            pos_ = 0;
            resync();
        }
        if (++since_ >= step_)
        {
            since_ = 0;
            for (int b = 0; b < bands_; ++b)
            {
                const auto i = static_cast<size_t> (b);
                const double arg = std::atan2 (l2_im_[i], l2_re_[i]);
                double d = arg - last_arg_[i];
                if (d > kPi)
                    d -= kTwoPi;
                else if (d < -kPi)
                    d += kTwoPi;
                state_.bands[i].phase += d;
                last_arg_[i] = arg;
            }
        }
    }
    state_.t_s = static_cast<double> (total_) / fs_;
}

const StrobeState& Strobe::state()
{
    // Until the box is full and both smoothing stages have settled, nothing is reliable.
    const bool settled = f_ref_ > 0.0
                         && static_cast<double> (count_) > period_ + 5.0 * kSmoothingPeriods * fs_ / f_ref_;
    for (int b = 0; b < kStrobeBands; ++b)
    {
        const auto i = static_cast<size_t> (b);
        auto& band = state_.bands[i];
        const double mag2 = l2_re_[i] * l2_re_[i] + l2_im_[i] * l2_im_[i];
        band.level = 2.0 * std::sqrt (mag2);
        if (!settled || band.level < kLevelFloor)
        {
            band.phase_sd = kUnreliable;
            continue;
        }
        // Whatever the smoothed phasor does not explain counts as noise: noise proper, but also
        // vibrato, a moving pitch, or a partial too far from n * f_ref to hold still.
        const double var_y = std::max (p2_[i] - mag2, 0.0);
        const double var_z = var_y * noise_gain_;
        band.phase_sd = std::min (kUnreliable, std::sqrt (0.5 * var_z / mag2));
    }
    return state_;
}

} // namespace diapason
