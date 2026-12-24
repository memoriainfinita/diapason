// SPDX-License-Identifier: AGPL-3.0-or-later
// Streaming port of diapason's reference analyzer, written in Python and measured against
// signals with a known answer.
//
// coarse: YIN on 2/25 s picks the note
// fine:   one lock-in per partial (complex demodulation, two cascaded box filters of whole
//         periods, four phase points per box, weighted linear fit of the unwrapped phase)
// window: 0.5 s down to 8 periods; shortened while the phase shows curvature
// fit:    with 3 or more partials, F0 and B from f_n = n F0 sqrt(1 + B n^2)

#include "diapason/analyzer.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>
#include <numeric>

namespace diapason
{
namespace
{
constexpr double kPi = std::numbers::pi;
constexpr double kCentsPerLn = 1200.0 / std::numbers::ln2;
constexpr double kYinFMin = 25.0;
constexpr double kYinFMax = 5000.0; // past a piano's C8 (4186 Hz), sharp and with A4 at 480 Hz
constexpr std::array<double, 5> kWindows { 0.5, 0.25, 0.125, 0.0625, 0.04 };
constexpr double kCorrelationInflation = std::numbers::sqrt2;
constexpr double kMinNoteShare = 0.01; // -20 dB: least share of the window power a note reading must carry

// Phase points per box of the lock-in. One point per box aliases a foreign partial leaking
// through the box's side lobes into a slow wobble that biases the slope, and leaves windows of
// a few periods too few points to test whether the pitch moves. Two leave the aliasing; eight
// measure the same as four.
constexpr int kPointsPerBox = 4;

// Neighbouring points inside a box are correlated by the filter itself. Residual correlation is
// read one box apart, and the variance of a fit over the dense points is scaled by the points
// per box: at one point per box this is the plain lag-1 rule.
double boxCorrelation (const double* r, int m)
{
    double rr = 0.0, rl = 0.0;
    for (int j = 0; j < m; ++j)
    {
        rr += r[j] * r[j];
        if (j >= kPointsPerBox)
            rl += r[j] * r[j - kPointsPerBox];
    }
    return std::clamp (rl / std::max (rr, 1e-300), 0.0, 0.95);
}

double boxInflation (double rho)
{
    return std::sqrt (static_cast<double> (kPointsPerBox))
         * std::max (kCorrelationInflation, std::sqrt ((1.0 + rho) / (1.0 - rho)));
}

constexpr int kYinLongSpan = 5;          // long YIN for noisy signals: 5 x 40 ms of integration
constexpr double kYinThreshold = 0.3;
constexpr double kYinLongThreshold = 0.65; // pure noise stays near 1 with the long integration

int nextPow2 (long long v)
{
    int p = 1;
    while (p < v)
        p <<= 1;
    return p;
}

double round6 (double v) { return std::round (v * 1e6) / 1e6; }
} // namespace

// ------------------------------------------------------------------------------------ setup

void Analyzer::prepare (const Config& config)
{
    config_ = config;
    fs_in_ = config.sample_rate;
    // Tuning needs no more than ~20 kHz of band: analyse at 40 kHz or more, by an integer factor.
    decim_ = std::clamp (static_cast<int> (fs_in_ / 40000.0), 1, 16);
    fs_ = fs_in_ / decim_;
    designDecimator();

    tau_max_ = static_cast<int> (fs_ / kYinFMin);
    tau_min_ = std::max (2, static_cast<int> (fs_ / kYinFMax));
    yin_n_ = 2 * tau_max_;
    yin_fft_ = nextPow2 ((2LL * kYinLongSpan + 1) * tau_max_);

    max_seg_ = static_cast<int> (std::ceil (kWindows[0] * fs_)) + 2;
    max_fft_ = nextPow2 (4LL * max_seg_);
    const int n_tw = std::max (max_fft_, yin_fft_);
    twiddle_.resize (static_cast<size_t> (n_tw / 2));
    for (int k = 0; k < n_tw / 2; ++k)
        twiddle_[static_cast<size_t> (k)] = std::polar (1.0, -2.0 * kPi * k / n_tw);

    cbuf_.assign (static_cast<size_t> (n_tw), {});
    cbuf2_.assign (static_cast<size_t> (yin_fft_), {});
    spec_cap_ = nextPow2 (2LL * max_seg_) / 2 + 1;
    spec_store_.assign (static_cast<size_t> (spec_cap_) * kSpecSlots, 0.0);
    median_.assign (static_cast<size_t> (spec_cap_), 0.0);
    seg_.assign (static_cast<size_t> (max_seg_), 0.0);
    yin_x_.assign (static_cast<size_t> ((kYinLongSpan + 1) * tau_max_), 0.0);
    yin_cs_.assign (static_cast<size_t> ((kYinLongSpan + 1) * tau_max_ + 1), 0.0);
    yin_d_.assign (static_cast<size_t> (tau_max_ + 1), 0.0);
    for (auto* v : { &c1re_, &c1im_, &c2re_, &c2im_ })
        v->assign (static_cast<size_t> (max_seg_ + 2), 0.0);
    zcap_ = max_seg_ + 2;
    for (auto* v : { &zt_, &zamp_, &zph_, &zw_, &zr_ })
        v->assign (static_cast<size_t> (zcap_), 0.0);
    for (auto* v : { &vt_, &vph_, &vw_ })
        v->assign (static_cast<size_t> (zcap_) * kMaxPartials, 0.0);

    ring_.assign (static_cast<size_t> (std::ceil (0.6 * fs_)) + static_cast<size_t> (yin_n_), 0.0f);
    hop_ = static_cast<int> (0.01 * fs_);
    span_ = static_cast<int> (0.05 * fs_);

    foreign_.assign (config.targets.size(), {});
    for (size_t i = 0; i < config.targets.size(); ++i)
    {
        auto& list = foreign_[i];
        for (size_t j = 0; j < config.targets.size(); ++j)
            if (j != i)
                for (int k = 1; k < kMaxPartials * 2; ++k)
                    list.push_back (k * config.targets[j].f_hz);
        std::sort (list.begin(), list.end());
    }
    frame_.targets.assign (config.targets.size(), Reading {});
    reset();
}

void Analyzer::retune (double sample_rate, double a4_hz)
{
    // Times are counted in samples and kept in seconds: at the corrected rate the same sample falls
    // at another time. The buffer lengths stay as prepared; a correction is a thousandth at most.
    const double stretch = fs_in_ / sample_rate;
    fs_in_ = sample_rate;
    fs_ = fs_in_ / decim_;
    seg_start_ *= stretch;
    last_onset_ *= stretch;
    // the segment's running pitch is in semitones from A4, and what sounded is now 1 / stretch higher
    if (has_seg_pitch_)
        seg_pitch_ += 12.0 * std::log2 (config_.a4_hz / (a4_hz * stretch));
    config_.sample_rate = sample_rate;
    config_.a4_hz = a4_hz;
}

void Analyzer::reset()
{
    std::fill (ring_.begin(), ring_.end(), 0.0f);
    total_ = 0;
    in_total_ = 0;
    decim_phase_ = 0;
    fir_pos_ = 0;
    std::fill (fir_hist_.begin(), fir_hist_.end(), 0.0);
    seg_total_ = -1;
    spec_slot_total_.fill (-1);
    spec_slot_used_.fill (0);
    spec_clock_ = 0;
    next_hop_end_ = hop_;
    hop_index_ = 0;
    db_count_ = 0;
    last_onset_ = 0.0;
    seg_start_ = 0.0;
    has_seg_pitch_ = false;
    seg_pitch_ = 0.0;
}

// ---------------------------------------------------------------------------------- history

void Analyzer::push (const float* samples, int count)
{
    in_total_ += count;
    if (decim_ == 1)
    {
        for (int i = 0; i < count; ++i)
            store (samples[i]);
        return;
    }
    const int taps = static_cast<int> (fir_.size());
    for (int i = 0; i < count; ++i)
    {
        // history kept twice, so the newest taps samples are always contiguous
        fir_hist_[static_cast<size_t> (fir_pos_)] = fir_hist_[static_cast<size_t> (fir_pos_ + taps)] = samples[i];
        if (++fir_pos_ == taps)
            fir_pos_ = 0;
        if (++decim_phase_ < decim_)
            continue;
        decim_phase_ = 0;
        const double* h = fir_hist_.data() + fir_pos_;
        double acc = 0.0;
        for (int k = 0; k < taps; ++k)
            acc += fir_[static_cast<size_t> (k)] * h[k];
        store (static_cast<float> (acc));
    }
}

void Analyzer::store (float sample)
{
    ring_[static_cast<size_t> (total_ % static_cast<long long> (ring_.size()))] = sample;
    ++total_;
    if (total_ == next_hop_end_)
        updateEnergy();
}

// Low-pass for the downsampling: Kaiser-windowed sinc, cut at half the analysis rate, 100 dB of
// stopband from 0.55 of the analysis rate (what aliases lands above the 0.45 the analysis uses).
// Odd length, so the delay is a whole number of input samples.
void Analyzer::designDecimator()
{
    fir_.clear();
    fir_hist_.clear();
    group_delay_ = 0;
    if (decim_ == 1)
        return;
    constexpr double kAttenuationDb = 100.0;
    const double beta = 0.1102 * (kAttenuationDb - 8.7);
    const double transition = 2.0 * kPi * 0.1 / decim_; // rad per input sample
    int taps = static_cast<int> (std::ceil ((kAttenuationDb - 8.0) / (2.285 * transition))) + 1;
    taps |= 1;
    group_delay_ = (taps - 1) / 2;
    auto bessel_i0 = [] (double x) {
        double sum = 1.0, term = 1.0;
        for (int k = 1; k < 50; ++k)
        {
            term *= (x / (2.0 * k)) * (x / (2.0 * k));
            sum += term;
            if (term < 1e-17 * sum)
                break;
        }
        return sum;
    };
    const double fc = 0.5 / decim_; // cycles per input sample
    fir_.resize (static_cast<size_t> (taps));
    double total = 0.0;
    for (int n = 0; n < taps; ++n)
    {
        const double x = n - group_delay_;
        const double sinc = x == 0.0 ? 2.0 * fc : std::sin (2.0 * kPi * fc * x) / (kPi * x);
        const double r = x / group_delay_;
        const double w = bessel_i0 (beta * std::sqrt (std::max (0.0, 1.0 - r * r))) / bessel_i0 (beta);
        fir_[static_cast<size_t> (n)] = sinc * w;
        total += fir_[static_cast<size_t> (n)];
    }
    for (auto& h : fir_)
        h /= total; // unit gain at DC
    fir_hist_.assign (static_cast<size_t> (2 * taps), 0.0);
}

// From the newest analysed sample to the newest input sample, plus the low-pass delay.
double Analyzer::lagSeconds() const
{
    return static_cast<double> (in_total_ - total_ * decim_ + group_delay_) / fs_in_;
}

void Analyzer::copyLast (int count, double* dst) const
{
    const auto size = static_cast<long long> (ring_.size());
    const long long start = total_ - count;
    for (int i = 0; i < count; ++i)
    {
        const long long k = start + i;
        dst[i] = k < 0 ? 0.0 : static_cast<double> (ring_[static_cast<size_t> (k % size)]);
    }
}

// Energy over 50 ms (longer than the lowest period) every 10 ms; an onset is a rise of more than
// 9 dB over the minimum of the previous 50 ms, at least 0.1 s after the previous one.
void Analyzer::updateEnergy()
{
    const auto size = static_cast<long long> (ring_.size());
    const long long ends = next_hop_end_;
    const long long starts = std::max (ends - span_, 0LL);
    double sum = 0.0;
    for (long long k = starts; k < ends; ++k)
    {
        const double v = ring_[static_cast<size_t> (k % size)];
        sum += v * v;
    }
    const double db = 20.0 * std::log10 (std::sqrt (sum / static_cast<double> (ends - starts) + 1e-20));

    if (hop_index_ >= 5 && db_count_ >= 5)
    {
        double lowest = std::numeric_limits<double>::infinity();
        for (int j = db_count_ - 5; j < db_count_; ++j)
            lowest = std::min (lowest, db_[static_cast<size_t> (j)]);
        const double when = static_cast<double> (hop_index_ * hop_) / fs_;
        if (db - lowest > 9.0 && db > -60.0 && when - last_onset_ > 0.1)
            last_onset_ = std::max (when - 0.01, 0.0);
    }

    if (db_count_ == static_cast<int> (db_.size()))
    {
        std::rotate (db_.begin(), db_.begin() + 1, db_.end());
        db_.back() = db;
    }
    else
    {
        db_[static_cast<size_t> (db_count_++)] = db;
    }
    ++hop_index_;
    next_hop_end_ += hop_;
}

// -------------------------------------------------------------------------------------- FFT

void Analyzer::fft (std::complex<double>* a, int n)
{
    for (int i = 1, j = 0; i < n; ++i)
    {
        int bit = n >> 1;
        for (; j & bit; bit >>= 1)
            j ^= bit;
        j ^= bit;
        if (i < j)
            std::swap (a[i], a[j]);
    }
    const int n_tw = static_cast<int> (twiddle_.size()) * 2;
    for (int len = 2; len <= n; len <<= 1)
    {
        const int half = len / 2;
        const int step = n_tw / len;
        for (int i = 0; i < n; i += len)
            for (int k = 0; k < half; ++k)
            {
                const auto u = a[i + k];
                const auto v = a[i + k + half] * twiddle_[static_cast<size_t> (k * step)];
                a[i + k] = u + v;
                a[i + k + half] = u - v;
            }
    }
}

// Magnitude spectrum of a Hann-windowed real segment, zero-padded to n (a power of two), through
// one complex FFT of n / 2 points (even samples in the real part, odd in the imaginary part).
void Analyzer::realSpectrum (const double* x, int len, int n, double* mag)
{
    const int h = n / 2;
    auto* z = cbuf_.data();
    const double denom = len > 1 ? len - 1 : 1;
    auto sample = [&] (int k) {
        return k < len ? x[k] * (0.5 - 0.5 * std::cos (2.0 * kPi * k / denom)) : 0.0;
    };
    for (int k = 0; k < h; ++k)
        z[k] = { sample (2 * k), sample (2 * k + 1) };
    fft (z, h);
    const int n_tw = static_cast<int> (twiddle_.size()) * 2;
    const int stride = n_tw / n;
    mag[0] = std::abs (z[0].real() + z[0].imag());
    mag[h] = std::abs (z[0].real() - z[0].imag());
    for (int k = 1; k < h; ++k)
    {
        const auto a = z[k];
        const auto b = std::conj (z[h - k]);
        const auto even = 0.5 * (a + b);
        const auto odd = std::complex<double> (0.0, -0.5) * (a - b);
        mag[k] = std::abs (even + twiddle_[static_cast<size_t> (k * stride)] * odd);
    }
}

// -------------------------------------------------------------------------------------- YIN

// span: integration window in units of tau_max (1 = the classic 2/25 s analysis; longer spans
// average the noise down without changing what the aperiodicity means).
bool Analyzer::yin (int span, double& f0, double& aperiodicity)
{
    const int w = span * tau_max_;
    const int len = w + tau_max_;
    if (total_ < len)
        return false;
    const int nfft = nextPow2 (static_cast<long long> (len) + w);
    copyLast (len, yin_x_.data());
    double mean = 0.0;
    for (int i = 0; i < len; ++i)
        mean += yin_x_[static_cast<size_t> (i)];
    mean /= len;
    for (int i = 0; i < len; ++i)
        yin_x_[static_cast<size_t> (i)] -= mean;

    // cross[tau] = sum_{k < w} x[k + tau] x[k], through the FFT
    auto* a = cbuf_.data();
    auto* b = cbuf2_.data();
    for (int i = 0; i < nfft; ++i)
    {
        a[i] = i < len ? std::complex<double> (yin_x_[static_cast<size_t> (i)], 0.0) : 0.0;
        b[i] = i < w ? std::complex<double> (yin_x_[static_cast<size_t> (i)], 0.0) : 0.0;
    }
    fft (a, nfft);
    fft (b, nfft);
    for (int i = 0; i < nfft; ++i)
        a[i] = std::conj (a[i] * std::conj (b[i])); // inverse via conjugation
    fft (a, nfft);

    yin_cs_[0] = 0.0;
    for (int i = 0; i < len; ++i)
        yin_cs_[static_cast<size_t> (i + 1)] = yin_cs_[static_cast<size_t> (i)] + yin_x_[static_cast<size_t> (i)] * yin_x_[static_cast<size_t> (i)];
    const double e1 = yin_cs_[static_cast<size_t> (w)];

    auto& cm = yin_d_;
    cm[0] = 1.0;
    double running = 0.0;
    for (int tau = 1; tau <= tau_max_; ++tau)
    {
        const double cross = a[tau].real() / nfft;
        const double e2 = yin_cs_[static_cast<size_t> (tau + w)] - yin_cs_[static_cast<size_t> (tau)];
        const double d = e1 + e2 - 2.0 * cross;
        running += d;
        cm[static_cast<size_t> (tau)] = running > 0.0 ? d * tau / running : 1.0;
    }

    int t = -1;
    for (int tau = tau_min_; tau < tau_max_; ++tau)
        if (cm[static_cast<size_t> (tau)] < 0.15)
        {
            t = tau;
            while (t + 1 < tau_max_ && cm[static_cast<size_t> (t + 1)] < cm[static_cast<size_t> (t)])
                ++t;
            break;
        }
    if (t < 0)
    {
        t = tau_min_;
        for (int tau = tau_min_; tau < tau_max_; ++tau)
            if (cm[static_cast<size_t> (tau)] < cm[static_cast<size_t> (t)])
                t = tau;
    }
    double shift = 0.0;
    if (t >= 1 && t < tau_max_)
    {
        const double p = cm[static_cast<size_t> (t - 1)], q = cm[static_cast<size_t> (t)], r = cm[static_cast<size_t> (t + 1)];
        const double den = p - 2.0 * q + r;
        shift = den != 0.0 ? 0.5 * (p - r) / den : 0.0;
    }
    f0 = fs_ / (t + shift);
    aperiodicity = cm[static_cast<size_t> (t)];
    return std::isfinite (f0);
}

// ---------------------------------------------------------------------------- fine measure

Analyzer::Lock Analyzer::lockin (const double* x, int n, double fc, int length)
{
    Lock out;
    const int L = length;
    if (n < 4 * L)
        return out;

    // demodulate: v = x e^{-j theta k}, prefix sums for the first box
    const double dtheta = 2.0 * kPi * fc / fs_;
    const std::complex<double> rot = std::polar (1.0, -dtheta);
    std::complex<double> ph (1.0, 0.0);
    c1re_[0] = c1im_[0] = 0.0;
    for (int k = 0; k < n; ++k)
    {
        if ((k & 1023) == 0)
            ph = std::polar (1.0, -dtheta * k);
        c1re_[static_cast<size_t> (k + 1)] = c1re_[static_cast<size_t> (k)] + x[k] * ph.real();
        c1im_[static_cast<size_t> (k + 1)] = c1im_[static_cast<size_t> (k)] + x[k] * ph.imag();
        ph *= rot;
    }
    // second box: prefix sums of the first box's output
    const int nb1 = n - L + 1;
    c2re_[0] = c2im_[0] = 0.0;
    for (int k = 0; k < nb1; ++k)
    {
        c2re_[static_cast<size_t> (k + 1)] = c2re_[static_cast<size_t> (k)] + (c1re_[static_cast<size_t> (k + L)] - c1re_[static_cast<size_t> (k)]);
        c2im_[static_cast<size_t> (k + 1)] = c2im_[static_cast<size_t> (k)] + (c1im_[static_cast<size_t> (k + L)] - c1im_[static_cast<size_t> (k)]);
    }
    if ((nb1 - L) / L + 1 < 6) // at least six whole boxes
        return out;
    const int stride = std::max (1, L / kPointsPerBox);
    const int m = (nb1 - L) / stride + 1;

    const double norm = 1.0 / (static_cast<double> (L) * L);
    double mean_w = 0.0;
    for (int j = 0; j < m; ++j)
    {
        const int idx = j * stride;
        const double re = (c2re_[static_cast<size_t> (idx + L)] - c2re_[static_cast<size_t> (idx)]) * norm;
        const double im = (c2im_[static_cast<size_t> (idx + L)] - c2im_[static_cast<size_t> (idx)]) * norm;
        const double amp = std::hypot (re, im);
        if (!(amp > 0.0))
            return out;
        zt_[static_cast<size_t> (j)] = (static_cast<double> (idx) + L - 1) / fs_;
        zamp_[static_cast<size_t> (j)] = amp;
        zph_[static_cast<size_t> (j)] = std::atan2 (im, re);
        zw_[static_cast<size_t> (j)] = amp * amp;
        mean_w += amp * amp;
    }
    mean_w /= m;

    // unwrap (as numpy.unwrap)
    double correction = 0.0;
    double prev_raw = zph_[0];
    for (int j = 1; j < m; ++j)
    {
        const double raw = zph_[static_cast<size_t> (j)];
        const double d = raw - prev_raw;
        double dd = std::fmod (d + kPi, 2.0 * kPi);
        if (dd < 0.0)
            dd += 2.0 * kPi;
        dd -= kPi;
        if (dd == -kPi && d > 0.0)
            dd = kPi;
        if (std::abs (d) >= kPi)
            correction += dd - d;
        prev_raw = raw;
        zph_[static_cast<size_t> (j)] = raw + correction;
    }

    double sw = 0.0, swt = 0.0, sum_amp2 = 0.0;
    for (int j = 0; j < m; ++j)
    {
        sum_amp2 += zw_[static_cast<size_t> (j)];
        zw_[static_cast<size_t> (j)] /= mean_w;
        sw += zw_[static_cast<size_t> (j)];
        swt += zw_[static_cast<size_t> (j)] * zt_[static_cast<size_t> (j)];
    }
    const double tc = swt / sw;

    // weighted linear fit; tt is centred on the weighted mean, so the normal matrix is diagonal
    double s_tt = 0.0, s_tph = 0.0, s_ph = 0.0, tmin = 1e300, tmax = -1e300;
    for (int j = 0; j < m; ++j)
    {
        const double tt = zt_[static_cast<size_t> (j)] - tc;
        const double w = zw_[static_cast<size_t> (j)];
        s_tt += w * tt * tt;
        s_tph += w * tt * zph_[static_cast<size_t> (j)];
        s_ph += w * zph_[static_cast<size_t> (j)];
        tmin = std::min (tmin, tt);
        tmax = std::max (tmax, tt);
    }
    const double slope = s_tph / s_tt;
    const double intercept = s_ph / sw;

    double s2 = 0.0;
    for (int j = 0; j < m; ++j)
    {
        const double tt = zt_[static_cast<size_t> (j)] - tc;
        const double w = zw_[static_cast<size_t> (j)];
        const double r = zph_[static_cast<size_t> (j)] - (intercept + slope * tt);
        s2 += w * r * r;
        zamp_[static_cast<size_t> (j)] = r * std::sqrt (w); // weighted residuals, for their correlation
    }
    s2 /= std::max (m - 2, 1);
    // Slowly drifting residuals (leakage, envelope, model error) are not white: inflate by the
    // effective number of independent samples, from the correlation one box apart.
    const double rho = boxCorrelation (zamp_.data(), m);
    const double inflation = boxInflation (rho);
    double slope_sd = std::sqrt (std::max (s2 / s_tt, 1e-30)) * inflation;

    // Split-half test: the frequency of each half of the window. A pitch that moved inside the
    // window (the end of a glide, a step) shows here even when the phase is not a clean parabola.
    // One partial rarely has enough points to decide; a real movement is the same relative change
    // in every partial, so the decision is pooled over the partials (pitchMoving).
    {
        double h[2][5] {}; // per half: sw, swt, swph, swtt, swtph
        for (int j = 0; j < m; ++j)
        {
            const double tt = zt_[static_cast<size_t> (j)] - tc;
            const double w = zw_[static_cast<size_t> (j)];
            const double phase = zph_[static_cast<size_t> (j)];
            double* a = h[tt < 0.0 ? 0 : 1];
            a[0] += w; a[1] += w * tt; a[2] += w * phase; a[3] += w * tt * tt; a[4] += w * tt * phase;
        }
        double sl[2] {}, icp[2] {}, stt[2] {}, centre[2] {};
        bool ok = m >= 12;
        for (int k = 0; k < 2 && ok; ++k)
        {
            const double* a = h[k];
            if (!(a[0] > 0.0))
            {
                ok = false;
                break;
            }
            const double mt = a[1] / a[0];
            stt[k] = a[3] - a[0] * mt * mt;
            if (!(stt[k] > 0.0))
            {
                ok = false;
                break;
            }
            sl[k] = (a[4] - a[1] * a[2] / a[0]) / stt[k];
            icp[k] = a[2] / a[0] - sl[k] * mt; // phase at tt = 0
            centre[k] = mt;
        }
        if (ok)
        {
            // The noise comes from the two-line model's residuals: the single line's residuals
            // contain the very movement being tested and would hide it.
            double s2h = 0.0;
            for (int j = 0; j < m; ++j)
            {
                const double tt = zt_[static_cast<size_t> (j)] - tc;
                const int k = tt < 0.0 ? 0 : 1;
                const double w = zw_[static_cast<size_t> (j)];
                const double r = zph_[static_cast<size_t> (j)] - (icp[k] + sl[k] * tt);
                s2h += w * r * r;
                zamp_[static_cast<size_t> (j)] = r * std::sqrt (w);
            }
            s2h /= std::max (m - 4, 1);
            const double inflh = boxInflation (boxCorrelation (zamp_.data(), m));
            const double var[2] { s2h / stt[0] * inflh * inflh, s2h / stt[1] * inflh * inflh };
            const double f_line = fc + slope / (2.0 * kPi);
            out.split_ok = f_line > 0.0;
            out.split_rel = (sl[1] - sl[0]) / (2.0 * kPi * f_line);
            out.split_rel_sd = std::sqrt (var[0] + var[1]) / (2.0 * kPi * f_line);
            out.split_dt = centre[1] - centre[0];
            out.split_span = tmax - tmin;
        }
    }

    // curvature: quadratic fit
    bool curved = false;
    if (m >= 8)
    {
        double S[5] {}, R[3] {};
        for (int j = 0; j < m; ++j)
        {
            const double tt = zt_[static_cast<size_t> (j)] - tc;
            const double w = zw_[static_cast<size_t> (j)];
            double p = w;
            for (int k = 0; k < 5; ++k)
            {
                S[k] += p;
                if (k < 3)
                    R[k] += p * zph_[static_cast<size_t> (j)];
                p *= tt;
            }
        }
        const double a00 = S[0], a01 = S[1], a02 = S[2], a11 = S[2], a12 = S[3], a22 = S[4];
        const double c00 = a11 * a22 - a12 * a12;
        const double c01 = -(a01 * a22 - a12 * a02);
        const double c02 = a01 * a12 - a11 * a02;
        const double det = a00 * c00 + a01 * c01 + a02 * c02;
        if (det != 0.0 && std::isfinite (det))
        {
            const double c11 = a00 * a22 - a02 * a02;
            const double c12 = -(a00 * a12 - a01 * a02);
            const double c22 = a00 * a11 - a01 * a01;
            const double i00 = c00 / det, i01 = c01 / det, i02 = c02 / det;
            const double i11 = c11 / det, i12 = c12 / det, i22 = c22 / det;
            const double q0 = i00 * R[0] + i01 * R[1] + i02 * R[2];
            const double q1 = i01 * R[0] + i11 * R[1] + i12 * R[2];
            const double q2 = i02 * R[0] + i12 * R[1] + i22 * R[2];
            double s22 = 0.0;
            for (int j = 0; j < m; ++j)
            {
                const double tt = zt_[static_cast<size_t> (j)] - tc;
                const double r = zph_[static_cast<size_t> (j)] - (q0 + q1 * tt + q2 * tt * tt);
                s22 += zw_[static_cast<size_t> (j)] * r * r;
            }
            s22 /= std::max (m - 3, 1);
            const double c_sd = std::sqrt (std::max (s22 * i22, 1e-30)) * inflation;
            const double span = tmax - tmin;
            curved = std::abs (q2) > 4.0 * c_sd && std::abs (q2) * span * span > 0.05;
        }
    }

    double f = fc + slope / (2.0 * kPi);
    double sd_hz = slope_sd / (2.0 * kPi);

    // Vibrato: the phase of a periodically modulated pitch is a line plus a sinusoid. If that
    // model explains the residuals of the line, the slope is the mean frequency over the window
    // whatever its length, and the centre pitch (geometric mean) follows from the depth.
    // Only when the line leaves a real residual (more than a milliradian RMS); below that the
    // residuals are numerical and the line is already the answer. The rate is common to every
    // partial, so the fit waits for the whole window (resolveVibrato).
    // Not on partials shared with another target: their phase carries the beat with it.
    if (vib_allowed_ && (curved || rho > 0.5) && s2 > 1e-6 && m >= 12)
    {
        out.vib_candidate = true;
        out.vib_m = m;
        out.vib_fc = fc;
        out.vib_tc = tc;
        out.vib_ssr_line = s2 * (m - 2 > 0 ? m - 2 : 1);
        out.vib_span = tmax - tmin;
        out.vib_amp = std::sqrt (sum_amp2 / m);
    }

    out.ok = true;
    out.f = f;
    out.sd_hz = sd_hz;
    out.level_db = 20.0 * std::log10 (2.0 * std::sqrt (sum_amp2 / m) + 1e-12);
    out.t_center = tc;
    out.curved = curved;
    out.box_len = L;
    return out;
}

namespace
{
constexpr int K = 6; // vibrato model: offset, slope, sin and cos at the rate and at twice the rate

// Inverse of a small symmetric positive matrix by Gauss-Jordan; false if singular.
bool invertK (double a[K][K], double inv[K][K])
{
    for (int i = 0; i < K; ++i)
        for (int j = 0; j < K; ++j)
            inv[i][j] = i == j ? 1.0 : 0.0;
    for (int c = 0; c < K; ++c)
    {
        int p = c;
        for (int r = c + 1; r < K; ++r)
            if (std::abs (a[r][c]) > std::abs (a[p][c]))
                p = r;
        if (!(std::abs (a[p][c]) > 0.0))
            return false;
        for (int j = 0; j < K; ++j)
        {
            std::swap (a[c][j], a[p][j]);
            std::swap (inv[c][j], inv[p][j]);
        }
        const double d = a[c][c];
        for (int j = 0; j < K; ++j)
        {
            a[c][j] /= d;
            inv[c][j] /= d;
        }
        for (int r = 0; r < K; ++r)
            if (r != c)
            {
                const double k = a[r][c];
                for (int j = 0; j < K; ++j)
                {
                    a[r][j] -= k * a[c][j];
                    inv[r][j] -= k * inv[c][j];
                }
            }
    }
    return true;
}
} // namespace

// Weighted fit of phase = c0 + slope tt + sinusoids at r and 2r (the second-order term of a
// vibrato that is sinusoidal in cents). The decimated points are evenly spaced, so the sinusoids
// advance by a fixed rotation, re-anchored every 64 points. Returns the weighted residual sum of
// squares; with stats, also the slope, its uncertainty and the amplitude at r.
double Analyzer::solveVibrato (int slot, double rate, Vibrato* stats) const
{
    const auto& lk = found_[static_cast<size_t> (slot)];
    const int m = lk.vib_m;
    const size_t base = static_cast<size_t> (slot) * static_cast<size_t> (zcap_);
    const double* t = vt_.data() + base;
    const double* y = vph_.data() + base;
    const double* w = vw_.data() + base;
    const double tc = lk.vib_tc;
    const double om = 2.0 * kPi * rate;
    // The rate search (no stats) runs on one point per box; the final fit on every point.
    const int step = stats != nullptr ? 1 : kPointsPerBox;
    const double dt = (t[1] - t[0]) * step;
    const double cs = std::cos (om * dt), sn = std::sin (om * dt);

    // centring the phase on its weighted mean keeps the closed-form residual well conditioned
    double sw = 0.0, swy = 0.0;
    for (int j = 0; j < m; j += step)
    {
        sw += w[j];
        swy += w[j] * y[j];
    }
    const double ybar = swy / sw;

    auto basisAt = [&] (int j, double& s, double& c, double b[K]) {
        if ((j & 63) == 0)
        {
            const double a = om * (t[j] - tc);
            s = std::sin (a);
            c = std::cos (a);
        }
        b[0] = 1.0;
        b[1] = t[j] - tc;
        b[2] = s;
        b[3] = c;
        b[4] = 2.0 * s * c;
        b[5] = c * c - s * s;
    };
    auto advance = [&] (double& s, double& c) {
        const double s1 = s * cs + c * sn;
        c = c * cs - s * sn;
        s = s1;
    };

    double a[K][K] {}, rhs[K] {}, syy = 0.0;
    double s = 0.0, c = 1.0;
    for (int j = 0; j < m; j += step)
    {
        double b[K];
        basisAt (j, s, c, b);
        const double yy = y[j] - ybar;
        syy += w[j] * yy * yy;
        for (int p = 0; p < K; ++p)
        {
            const double wb = w[j] * b[p];
            rhs[p] += wb * yy;
            for (int q = p; q < K; ++q)
                a[p][q] += wb * b[q];
        }
        advance (s, c);
    }
    for (int p = 0; p < K; ++p)
        for (int q = 0; q < p; ++q)
            a[p][q] = a[q][p];
    double inv[K][K];
    if (!invertK (a, inv))
        return std::numeric_limits<double>::infinity();
    double coef[K] {};
    for (int p = 0; p < K; ++p)
        for (int q = 0; q < K; ++q)
            coef[p] += inv[p][q] * rhs[q];

    if (stats == nullptr)
    {
        double explained = 0.0;
        for (int p = 0; p < K; ++p)
            explained += coef[p] * rhs[p];
        return std::max (syy - explained, 0.0);
    }

    double ssr = 0.0;
    s = 0.0;
    c = 1.0;
    for (int j = 0; j < m; ++j)
    {
        double b[K];
        basisAt (j, s, c, b);
        double model = 0.0;
        for (int p = 0; p < K; ++p)
            model += coef[p] * b[p];
        const double r = (y[j] - ybar) - model;
        ssr += w[j] * r * r;
        zr_[static_cast<size_t> (j)] = r * std::sqrt (w[j]);
        advance (s, c);
    }
    const double s2 = ssr / std::max (m - K, 1);
    const double inflation = boxInflation (boxCorrelation (zr_.data(), m));
    stats->rate = rate;
    stats->slope = coef[1];
    stats->slope_sd = std::sqrt (std::max (s2 * inv[1][1], 1e-30)) * inflation;
    stats->amplitude = std::hypot (coef[2], coef[3]);
    return ssr;
}

void Analyzer::keepVibratoCandidate (int slot)
{
    const auto& lk = found_[static_cast<size_t> (slot)];
    const size_t base = static_cast<size_t> (slot) * static_cast<size_t> (zcap_);
    std::copy_n (zt_.begin(), lk.vib_m, vt_.begin() + static_cast<std::ptrdiff_t> (base));
    std::copy_n (zph_.begin(), lk.vib_m, vph_.begin() + static_cast<std::ptrdiff_t> (base));
    std::copy_n (zw_.begin(), lk.vib_m, vw_.begin() + static_cast<std::ptrdiff_t> (base));
}

// A vibrato modulates every partial at the same rate, partial n with n times the phase
// excursion. The rate is searched once, on the candidate with the largest n x amplitude (the
// highest phase signal-to-noise), over 4..12 Hz with at least two cycles in the window: a
// 0.2 Hz grid, then a golden-section search around its minimum. Each candidate is then fitted
// at that rate and keeps the vibrato model only if it explains the line's residuals.
void Analyzer::resolveVibrato (int count)
{
    int best = -1;
    double best_score = 0.0;
    for (int k = 0; k < count; ++k)
    {
        const auto& lk = found_[static_cast<size_t> (k)];
        const double score = lk.n * lk.vib_amp;
        if (lk.vib_candidate && score > best_score)
        {
            best = k;
            best_score = score;
        }
    }
    if (best < 0)
        return;

    const double r_min = std::max (4.0, 2.0 / found_[static_cast<size_t> (best)].vib_span);
    const double r_max = 12.0;
    if (r_min > r_max)
        return;

    double centre = r_min, centre_ssr = std::numeric_limits<double>::infinity();
    for (double r = r_min; r <= r_max + 1e-9; r += 0.2)
        if (const double e = solveVibrato (best, r, nullptr); e < centre_ssr)
        {
            centre_ssr = e;
            centre = r;
        }
    constexpr double kGolden = 0.6180339887498949;
    double lo = std::max (r_min, centre - 0.2), hi = std::min (r_max, centre + 0.2);
    double x1 = hi - kGolden * (hi - lo), x2 = lo + kGolden * (hi - lo);
    double e1 = solveVibrato (best, x1, nullptr), e2 = solveVibrato (best, x2, nullptr);
    while (hi - lo > 1e-3)
    {
        if (e1 < e2)
        {
            hi = x2;
            x2 = x1;
            e2 = e1;
            x1 = hi - kGolden * (hi - lo);
            e1 = solveVibrato (best, x1, nullptr);
        }
        else
        {
            lo = x1;
            x1 = x2;
            e1 = e2;
            x2 = lo + kGolden * (hi - lo);
            e2 = solveVibrato (best, x2, nullptr);
        }
    }
    double rate = 0.5 * (lo + hi);
    if (centre_ssr < std::min (e1, e2))
        rate = centre;

    for (int k = 0; k < count; ++k)
    {
        auto& lk = found_[static_cast<size_t> (k)];
        if (!lk.vib_candidate)
            continue;
        lk.vib_candidate = false;
        if (2.0 / lk.vib_span > rate)
            continue; // fewer than two cycles of this rate in this partial's data
        Vibrato v;
        const double ssr = solveVibrato (k, rate, &v);
        if (!(ssr < 0.1 * lk.vib_ssr_line) || !(v.amplitude > 0.0))
            continue;
        const double f_mean = lk.vib_fc + v.slope / (2.0 * kPi);
        // The two box filters pass a phase modulation at the vibrato rate scaled by their response,
        // sinc^2: undo it, or the depth (and the centre pitch it corrects) comes out short in the
        // low register, where the boxes are long.
        const double x_box = kPi * v.rate * lk.box_len / fs_;
        const double h_box = x_box > 1e-9 ? std::pow (std::sin (x_box) / (lk.box_len * std::sin (kPi * v.rate / fs_)), 2.0) : 1.0;
        if (!(h_box > 0.2))
            continue; // the boxes nearly null this rate: the depth cannot be recovered
        const double delta = v.rate * v.amplitude / (f_mean * h_box); // relative frequency deviation
        if (kCentsPerLn * delta < 2.0)
            continue; // shallower than 2 cents is not called vibrato
        const double i0 = 1.0 + delta * delta / 4.0 + delta * delta * delta * delta / 64.0;
        lk.f = f_mean / i0;
        lk.sd_hz = v.slope_sd / (2.0 * kPi);
        lk.curved = false;
        lk.split_ok = false; // the vibrato model explains the movement
        lk.vibrato = true;
        lk.vibrato_rate = v.rate;
        lk.vibrato_depth_cents = kCentsPerLn * delta;
    }
}

double Analyzer::spectrumPeak (double lo, double hi, double floor, double lobe_hz, bool& ok)
{
    ok = false;
    const int nbins = spec_fft_ / 2 + 1;
    const double bin_hz = fs_ / spec_fft_;
    auto index = [&] (double f) { return std::clamp (static_cast<int> (std::ceil (f / bin_hz - 1e-9)), 0, nbins); };
    const int i0 = index (lo), i1 = index (hi);
    if (i1 - i0 < 3)
        return 0.0;
    int i = i0;
    for (int k = i0 + 1; k < i1; ++k)
        if (spec_mag_[k] > spec_mag_[i])
            i = k;
    const double peak = spec_mag_[i];

    // prominence against a neighbourhood several main lobes wide
    const double centre = 0.5 * (lo + hi);
    const double reach = std::max (0.5 * (hi - lo), 5.0 * lobe_hz);
    const int r0 = index (std::max (centre - reach, 0.0)), r1 = index (centre + reach);
    const int count = r1 - r0;
    if (count <= 0)
        return 0.0;
    std::copy (spec_mag_ + r0, spec_mag_ + r1, median_.begin());
    auto mid = median_.begin() + count / 2;
    std::nth_element (median_.begin(), mid, median_.begin() + count);
    double median = *mid;
    if (count % 2 == 0)
        median = 0.5 * (median + *std::max_element (median_.begin(), mid));
    if (peak < floor || peak < 4.0 * median)
        return 0.0;

    double shift = 0.0;
    if (i > 0 && i < nbins - 1)
    {
        const double a = std::log (spec_mag_[i - 1] + 1e-30);
        const double b = std::log (spec_mag_[i] + 1e-30);
        const double c = std::log (spec_mag_[i + 1] + 1e-30);
        const double den = a - 2.0 * b + c;
        shift = den != 0.0 ? 0.5 * (a - c) / den : 0.0;
    }
    ok = true;
    return (i + shift) * bin_hz;
}

Analyzer::Fit Analyzer::fitF1 (const Lock* parts, int count) const
{
    Fit out;
    if (count < 3)
    {
        double sw = 0.0, swv = 0.0;
        for (int i = 0; i < count; ++i)
        {
            const double v = parts[i].f / parts[i].n;
            const double sd = parts[i].sd_hz / parts[i].n;
            const double w = 1.0 / (sd * sd);
            sw += w;
            swv += w * v;
        }
        const double f1 = swv / sw;
        double sd = std::sqrt (1.0 / sw);
        if (count > 1)
        {
            double chi2 = 0.0;
            for (int i = 0; i < count; ++i)
            {
                const double v = parts[i].f / parts[i].n;
                const double s = parts[i].sd_hz / parts[i].n;
                chi2 += (v - f1) * (v - f1) / (s * s);
            }
            sd *= std::sqrt (std::max (chi2 / (count - 1), 1.0));
        }
        out.ok = std::isfinite (f1) && std::isfinite (sd);
        out.f1 = f1;
        out.sd = sd;
        return out;
    }

    // (f_n / n)^2 = a + b n^2, with a = F0^2 and b = F0^2 B
    double s0 = 0.0, s1 = 0.0, s2 = 0.0, r0 = 0.0, r1 = 0.0;
    for (int i = 0; i < count; ++i)
    {
        const double n = parts[i].n;
        const double y = (parts[i].f / n) * (parts[i].f / n);
        const double sy = 2.0 * parts[i].f / (n * n) * parts[i].sd_hz;
        const double w = 1.0 / (sy * sy);
        s0 += w;
        s1 += w * n * n;
        s2 += w * n * n * n * n;
        r0 += w * y;
        r1 += w * n * n * y;
    }
    const double det = s0 * s2 - s1 * s1;
    if (det == 0.0 || !std::isfinite (det))
        return out;
    double c00 = s2 / det, c01 = -s1 / det, c11 = s0 / det;
    const double a = c00 * r0 + c01 * r1;
    const double b = c01 * r0 + c11 * r1;
    double chi2 = 0.0;
    for (int i = 0; i < count; ++i)
    {
        const double n = parts[i].n;
        const double y = (parts[i].f / n) * (parts[i].f / n);
        const double sy = 2.0 * parts[i].f / (n * n) * parts[i].sd_hz;
        const double r = y - (a + b * n * n);
        chi2 += r * r / (sy * sy);
    }
    const int dof = count - 2;
    if (dof > 0)
    {
        const double scale = std::max (chi2 / dof, 1.0);
        c00 *= scale;
        c01 *= scale;
        c11 *= scale;
    }
    const double f1sq = a + b;
    if (f1sq <= 0.0 || a <= 0.0)
        return fitF1 (parts, 2);
    out.f1 = std::sqrt (f1sq);
    out.sd = std::sqrt (std::max ((c00 + c11 + 2.0 * c01) / (4.0 * f1sq), 0.0));
    out.b = b / a;
    out.has_b = true;
    out.ok = std::isfinite (out.f1) && std::isfinite (out.sd);
    return out;
}

int Analyzer::measure (double f1_guess, double window_s, double band_rel, const std::vector<double>* foreign,
                       bool& curved_any, int& found_count)
{
    found_count = 0;
    curved_any = false;
    int overlapped = 0;

    seg_len_ = std::min ({ static_cast<int> (std::ceil (window_s * fs_ - 1e-9)), max_seg_, static_cast<int> (total_) });
    const int len = seg_len_;
    if (seg_total_ != total_)
    {
        seg_total_ = total_;
        seg_have_ = static_cast<int> (std::min<long long> (max_seg_, total_));
        copyLast (seg_have_, seg_.data());
    }
    const double* x = seg_.data() + (seg_have_ - len);
    const int period = std::max (static_cast<int> (std::lround (fs_ / f1_guess)), 2);
    const double win_s = len / fs_;
    double power = 0.0;
    for (int k = 0; k < len; ++k)
        power += x[k] * x[k];
    seg_power_ = power / std::max (len, 1);

    // The spectrum only locates each partial within the lock-in's capture range; the lock-in
    // measures. Spectra of this instant are kept by window length and shared by every target.
    int slot = -1;
    for (int k = 0; k < kSpecSlots && slot < 0; ++k)
        if (spec_slot_total_[static_cast<size_t> (k)] == total_ && spec_slot_len_[static_cast<size_t> (k)] == len)
            slot = k;
    if (slot < 0)
    {
        slot = static_cast<int> (std::min_element (spec_slot_used_.begin(), spec_slot_used_.end()) - spec_slot_used_.begin());
        const auto u = static_cast<size_t> (slot);
        double* mag = spec_store_.data() + u * static_cast<size_t> (spec_cap_);
        const int nfft = nextPow2 (2LL * len);
        realSpectrum (x, len, nfft, mag);
        double peak_all = 0.0;
        for (int k = 0; k <= nfft / 2; ++k)
            peak_all = std::max (peak_all, mag[k]);
        spec_slot_total_[u] = total_;
        spec_slot_len_[u] = len;
        spec_slot_fft_[u] = nfft;
        spec_slot_floor_[u] = peak_all * std::pow (10.0, -70.0 / 20.0);
    }
    const auto u = static_cast<size_t> (slot);
    spec_slot_used_[u] = ++spec_clock_;
    spec_mag_ = spec_store_.data() + u * static_cast<size_t> (spec_cap_);
    spec_fft_ = spec_slot_fft_[u];
    const double floor = spec_slot_floor_[u];
    const double resolution = 2.0 / win_s;
    const double nyquist = 0.45 * fs_;

    auto distance = [foreign] (double f) {
        if (foreign == nullptr || foreign->empty())
            return std::numeric_limits<double>::infinity();
        auto it = std::lower_bound (foreign->begin(), foreign->end(), f);
        double d = std::numeric_limits<double>::infinity();
        if (it != foreign->end())
            d = *it - f;
        if (it != foreign->begin())
            d = std::min (d, f - *(it - 1));
        return d;
    };

    double f1_est = f1_guess, b_est = 0.0;
    for (int n = 1; n <= kMaxPartials; ++n)
    {
        const double pred = n * f1_est * std::sqrt ((1.0 + b_est * n * n) / (1.0 + b_est));
        if (pred >= nyquist)
            break;
        double half = band_rel > 0.0 ? std::min (0.25 * f1_est, band_rel * pred) : 0.25 * f1_est;
        double d = distance (pred);
        if (d < resolution + 0.012 * pred)
        {
            ++overlapped;
            continue;
        }
        half = std::min (half, 0.5 * d); // never reach into another target's partial
        bool ok = false;
        const double fp = spectrumPeak (pred - half, pred + half, floor, resolution, ok);
        if (!ok)
            continue;
        // The box filters null multiples of f1 around fc; a foreign partial is not on that grid, so
        // lengthen the filter (whole periods) until it falls outside the main lobe.
        d = distance (fp);
        const int m = std::isfinite (d) ? std::max (1, static_cast<int> (std::ceil (1.5 * f1_est / d))) : 1;
        if (7LL * m * period > len)
        {
            ++overlapped; // cannot be separated in this window
            continue;
        }
        Lock lk = lockin (x, len, fp, m * period);
        if (!lk.ok)
            continue;
        lk.n = n;
        found_[static_cast<size_t> (found_count)] = lk;
        if (lk.vib_candidate)
            keepVibratoCandidate (found_count);
        ++found_count;
        if (found_count >= 2)
        {
            const Fit fit = fitF1 (found_.data(), found_count);
            if (fit.ok)
            {
                f1_est = fit.f1;
                if (fit.has_b && fit.b >= 0.0 && fit.b < 0.1)
                    b_est = fit.b;
            }
        }
    }
    resolveVibrato (found_count);
    for (int k = 0; k < found_count; ++k)
        curved_any = curved_any || found_[static_cast<size_t> (k)].curved;
    double rel = 0.0, rel_sd = 0.0, dt = 0.0;
    const bool moved = pitchMoving (found_.data(), found_count, rel, rel_sd, dt);
    moved_cents_per_s_ = moved && dt > 0.0 ? kCentsPerLn * rel / dt : 0.0;
    curved_any = curved_any || moved;
    return overlapped;
}

void Analyzer::readingFrom (const Lock* parts, int count, int target, bool overlap, Reading& out) const
{
    out.valid = false;
    const Fit fit = fitF1 (parts, count);
    if (!fit.ok || !(fit.f1 > 0.0) || !std::isfinite (fit.f1))
        return;
    const double a4 = config_.a4_hz;
    out.midi = static_cast<int> (std::lround (69.0 + 12.0 * std::log2 (fit.f1 / a4)));
    const double ref = target >= 0 ? config_.targets[static_cast<size_t> (target)].f_hz
                                   : a4 * std::pow (2.0, (out.midi - 69) / 12.0);
    out.f0_hz = fit.f1;
    out.cents = kCentsPerLn * std::log (fit.f1 / ref);
    out.uncertainty_cents = kCentsPerLn * fit.sd / fit.f1;
    out.has_b = fit.has_b;
    out.inharmonicity_b = fit.b;
    out.overlap = overlap;
    out.target = target;
    out.confidence = -1.0;
    out.partial_count = count;
    out.vibrato = false;
    out.drift_cents_per_s = 0.0;
    double rel = 0.0, rel_sd = 0.0, dt = 0.0;
    if (pitchMoving (parts, count, rel, rel_sd, dt))
    {
        // The window mixes pitches: the line is off by up to half the change between its halves.
        out.uncertainty_cents = std::hypot (out.uncertainty_cents, 0.5 * kCentsPerLn * rel);
        out.drift_cents_per_s = dt > 0.0 ? kCentsPerLn * rel / dt : 0.0;
    }
    // A vibrato moves every partial; the strongest one shows it best. A weak partial whose noisy
    // phase fits the model while the strongest does not is not a vibrato.
    int strongest = -1;
    for (int i = 0; i < count; ++i)
        if (strongest < 0 || parts[i].level_db > parts[strongest].level_db)
            strongest = i;
    if (strongest >= 0 && parts[strongest].vibrato)
    {
        out.vibrato = true;
        out.vibrato_rate_hz = parts[strongest].vibrato_rate;
        out.vibrato_depth_cents = parts[strongest].vibrato_depth_cents;
    }
    for (int i = 0; i < count; ++i)
        out.partials[static_cast<size_t> (i)] = { parts[i].n, parts[i].f, kCentsPerLn * parts[i].sd_hz / parts[i].f, parts[i].level_db };
    out.valid = true;
}

// Largest g > 1 whose multiples carry at least 90 % of the found partials' power (1 if none), and
// the strongest of those partials. A stray noise peak cannot hide an octave error this way.
// Did the pitch move inside the window? Pools the split-half change of the partials without a
// vibrato model (weighted by 1/sd^2): a real movement is the same relative change in all of them,
// noise is not. rel: relative change between the halves; dt: seconds between their centres.
// Floor as the curvature test: under 0.05 rad over the window in every partial it is not a movement.
bool Analyzer::pitchMoving (const Lock* parts, int count, double& rel, double& rel_sd, double& dt)
{
    double sw = 0.0, swr = 0.0, swdt = 0.0, phase_effect = 0.0;
    for (int i = 0; i < count; ++i)
    {
        const Lock& p = parts[i];
        if (!p.split_ok || !(p.split_rel_sd > 0.0))
            continue;
        const double w = 1.0 / (p.split_rel_sd * p.split_rel_sd);
        sw += w;
        swr += w * p.split_rel;
        swdt += w * p.split_dt;
    }
    if (!(sw > 0.0))
        return false;
    rel = swr / sw;
    rel_sd = 1.0 / std::sqrt (sw);
    dt = swdt / sw;
    for (int i = 0; i < count; ++i)
        if (parts[i].split_ok)
            phase_effect = std::max (phase_effect, 2.0 * kPi * std::abs (rel) * parts[i].f * parts[i].split_span);
    return std::abs (rel) > 3.0 * rel_sd && phase_effect > 0.05;
}

int Analyzer::subharmonicFactor (int found, int& strongest) const
{
    double total = 0.0;
    for (int k = 0; k < found; ++k)
        total += std::pow (10.0, found_[static_cast<size_t> (k)].level_db / 10.0);
    for (int g = kMaxPartials; g >= 2; --g)
    {
        double share = 0.0, best = -1.0;
        int pick = -1;
        for (int k = 0; k < found; ++k)
        {
            const auto& p = found_[static_cast<size_t> (k)];
            if (p.n % g != 0)
                continue;
            const double power = std::pow (10.0, p.level_db / 10.0);
            share += power;
            if (power > best)
            {
                best = power;
                pick = k;
            }
        }
        if (pick >= 0 && share >= 0.9 * total)
        {
            strongest = pick;
            return g;
        }
    }
    return 1;
}

bool Analyzer::adaptive (double f_guess, double seg_start, int target, Reading& out)
{
    out.valid = false;
    const double available = innerTime() - seg_start;
    const double min_w = std::max (8.0 / f_guess, 0.03);
    if (available < min_w)
        return false;
    const double band_rel = target >= 0 ? 0.03 : 0.0;
    const std::vector<double>* foreign = target >= 0 ? &foreign_[static_cast<size_t> (target)] : nullptr;

    // candidate windows, longest first, clipped to what the segment offers and to 8 periods
    std::array<double, kWindows.size()> windows {};
    int count = 0;
    for (double w : kWindows)
    {
        const double v = round6 (std::max (std::min (w, available), min_w));
        if (std::find (windows.begin(), windows.begin() + count, v) == windows.begin() + count)
            windows[static_cast<size_t> (count++)] = v;
    }
    std::sort (windows.begin(), windows.begin() + count, std::greater<>());

    // A slow drift moves the pitch inside the long window, but a shorter one that holds still gives
    // the reading, and inside it the pitch does not move. The rate seen by the longest window that
    // moved is the one reported, so a slow drift still shows.
    double drift_seen = 0.0;
    for (int i = 0; i < count; ++i)
    {
        const double w = windows[static_cast<size_t> (i)];
        bool curved = false;
        int found = 0;
        int overlapped = measure (f_guess, w, band_rel, foreign, curved, found);
        if (target < 0 && found > 0)
        {
            // Subharmonic guess: if the multiples of g > 1 carry the partials' power, the note is
            // g times higher (a noisy coarse estimate an octave or more low). Measure again from
            // the strongest of those partials.
            int strongest = -1;
            const int g = subharmonicFactor (found, strongest);
            if (g > 1)
            {
                const auto& p = found_[static_cast<size_t> (strongest)];
                f_guess = p.f / p.n * g;
                overlapped = measure (f_guess, w, band_rel, foreign, curved, found);
                if (found > 0 && subharmonicFactor (found, strongest) > 1)
                    return false; // still ambiguous: no reading rather than a wrong note
            }
        }
        bool overlap = false;
        if (found == 0 && target >= 0 && overlapped > 0)
        {
            // Every partial overlaps another target: measure anyway, flagged. A coinciding foreign
            // partial can pull each estimate by up to the separation that could not be resolved.
            vib_allowed_ = false;
            measure (f_guess, w, band_rel, nullptr, curved, found);
            vib_allowed_ = true;
            for (int k = 0; k < found; ++k)
                found_[static_cast<size_t> (k)].sd_hz = std::max (found_[static_cast<size_t> (k)].sd_hz,
                                                                  2.0 / w + 0.012 * found_[static_cast<size_t> (k)].f);
            overlap = true;
        }
        if (found == 0)
            return false;
        if (curved && i + 1 < count)
        {
            if (drift_seen == 0.0)
                drift_seen = moved_cents_per_s_;
            continue; // the pitch moves inside this window: try a shorter one
        }
        readingFrom (found_.data(), found, target, overlap, out);
        if (!out.valid)
            return false;
        if (target < 0)
        {
            // A note must explain part of what sounds: partials locked on noise peaks under a
            // subharmonic guess carry almost none of the window's power.
            double partial_power = 0.0;
            for (int k = 0; k < found; ++k)
            {
                const double a = std::pow (10.0, found_[static_cast<size_t> (k)].level_db / 20.0);
                partial_power += 0.5 * a * a;
            }
            if (partial_power < kMinNoteShare * seg_power_)
            {
                out.valid = false;
                return false;
            }
        }
        if (out.drift_cents_per_s == 0.0)
            out.drift_cents_per_s = drift_seen;
        int strongest = 0;
        for (int k = 1; k < found; ++k)
            if (found_[static_cast<size_t> (k)].level_db > found_[static_cast<size_t> (strongest)].level_db)
                strongest = k;
        out.age_s = seg_len_ / fs_ - found_[static_cast<size_t> (strongest)].t_center + lagSeconds();
        return true;
    }
    return false;
}

// ---------------------------------------------------------------------------------- analyze

const Frame& Analyzer::analyze()
{
    frame_.t_s = timeSeconds();
    frame_.has_note = false;
    frame_.note.valid = false;
    frame_.target_count = 0;
    frame_.age_s = 0.0;
    for (auto& r : frame_.targets)
        r.valid = false;

    if (total_ < yin_n_)
        return frame_;

    bool loud = false;
    for (int j = std::max (db_count_ - 3, 0); j < db_count_; ++j)
        loud = loud || db_[static_cast<size_t> (j)] > -60.0;
    if (!loud)
        return frame_;

    const double t = innerTime();
    const double prev_onset = last_onset_;

    if (config_.targets.empty())
    {
        double f_c = 0.0, aper = 1.0;
        int span = 1;
        bool periodic = yin (1, f_c, aper) && aper < kYinThreshold;
        if (!periodic)
        {
            // Noisy signal: integrate longer before deciding there is no note.
            span = kYinLongSpan;
            periodic = yin (span, f_c, aper) && aper < kYinLongThreshold;
        }
        if (periodic && f_c > kYinFMin && f_c < kYinFMax)
        {
            const double pitch = 69.0 + 12.0 * std::log2 (f_c / config_.a4_hz);
            // New segment only when the pitch leaves the segment's running mean by more than
            // 90 cents: vibrato swings around that mean and must not restart the measurement;
            // a change of a semitone or more does.
            if (has_seg_pitch_ && std::abs (pitch - seg_pitch_) <= 0.9)
                seg_pitch_ += 0.1 * (pitch - seg_pitch_);
            else
            {
                seg_start_ = std::max (t - (span + 1) * tau_max_ / fs_, prev_onset);
                seg_pitch_ = pitch;
                has_seg_pitch_ = true;
            }
            seg_start_ = std::max (seg_start_, prev_onset);
            if (adaptive (f_c, seg_start_, -1, frame_.note))
            {
                frame_.note.confidence = std::max (0.0, 1.0 - aper);
                frame_.has_note = true;
                frame_.age_s = frame_.note.age_s;
            }
        }
    }
    else
    {
        for (size_t i = 0; i < config_.targets.size(); ++i)
        {
            Reading& r = frame_.targets[i];
            if (adaptive (config_.targets[i].f_hz, prev_onset, static_cast<int> (i), r))
            {
                ++frame_.target_count;
                frame_.age_s = std::max (frame_.age_s, r.age_s);
            }
        }
    }
    return frame_;
}

} // namespace diapason
