// SPDX-License-Identifier: AGPL-3.0-or-later
// diapason measurement core. No JUCE dependency.
#pragma once

#include <array>
#include <complex>
#include <cstddef>
#include <string>
#include <vector>

namespace diapason
{

inline constexpr int kMaxPartials = 12;

struct Target
{
    std::string id;
    double f_hz = 0.0;
};

struct PartialReading
{
    int n = 0;
    double f_hz = 0.0;
    double uncertainty_cents = 0.0;
    double level_db = 0.0;
};

struct Reading
{
    bool valid = false;
    int midi = 0;
    double f0_hz = 0.0;              // partial 1, physical frequency (after clock calibration)
    double cents = 0.0;              // against equal temperament (note mode) or the target
    double uncertainty_cents = 0.0;  // 1 sigma
    double confidence = -1.0;        // < 0: not reported
    bool has_b = false;
    double inharmonicity_b = 0.0;
    bool overlap = false;            // targets mode: depends on partials shared with another target
    bool vibrato = false;            // f0_hz is then the vibrato's centre pitch
    double vibrato_rate_hz = 0.0;
    double vibrato_depth_cents = 0.0;
    double drift_cents_per_s = 0.0;  // the pitch is moving at this rate (0: steady within the window)
    int target = -1;                // index into Config::targets, -1 in note mode
    double age_s = 0.0;              // how far back from the frame time the reading describes
    int partial_count = 0;
    std::array<PartialReading, kMaxPartials> partials{};
};

struct Frame
{
    double t_s = 0.0;    // physical time of the newest sample
    bool has_note = false;
    Reading note;
    int target_count = 0; // readings in `targets` that are valid
    std::vector<Reading> targets;
    double age_s = 0.0;
    bool any() const { return has_note || target_count > 0; }
};

struct Config
{
    double sample_rate = 48000.0;  // physical rate: nominal * (1 + clock_ppm / 1e6)
    double a4_hz = 440.0;
    std::vector<Target> targets;   // empty: single-note mode
};

// Streaming analyzer. push() any block size; analyze() measures at the current time.
// prepare() allocates everything; push() and analyze() never allocate.
// Not thread-safe: use from one thread (the plugin's analysis thread).
class Analyzer
{
public:
    void prepare (const Config& config);
    void reset();
    // Changes the reference pitch and the clock correction (sample_rate: the same nominal rate,
    // corrected) without losing the signal already heard, so a reading goes on through the change.
    void retune (double sample_rate, double a4_hz);
    void push (const float* samples, int count);
    const Frame& analyze();

    // In input samples and physical seconds, whatever the internal analysis rate.
    double timeSeconds() const { return static_cast<double> (in_total_) / fs_in_; }
    long long samplesPushed() const { return in_total_; }
    int yinLength() const { return yin_n_ * decim_ + group_delay_; }
    double analysisRate() const { return fs_; }
    const Config& config() const { return config_; }

private:
    struct Lock
    {
        bool ok = false;
        double f = 0.0, sd_hz = 0.0, level_db = 0.0, t_center = 0.0;
        bool curved = false;
        // Split-half test: relative frequency change between the two halves of the window, its
        // sd, the time between the halves' centres and the data span. Pooled by pitchMoving().
        bool split_ok = false;
        double split_rel = 0.0, split_rel_sd = 0.0, split_dt = 0.0, split_span = 0.0;
        int box_len = 0; // length of each of the two box filters, in analysis samples
        int n = 0;
        bool vibrato = false;
        double vibrato_rate = 0.0, vibrato_depth_cents = 0.0;
        // The line left a structured residual: a vibrato candidate, resolved by resolveVibrato()
        // once every partial of the window is measured. Its decimated phase is kept in its slot.
        bool vib_candidate = false;
        int vib_m = 0;
        double vib_fc = 0.0, vib_tc = 0.0, vib_ssr_line = 0.0, vib_span = 0.0, vib_amp = 0.0;
    };

    struct Vibrato
    {
        bool ok = false;
        double rate = 0.0, amplitude = 0.0, slope = 0.0, slope_sd = 0.0;
    };

    struct Fit
    {
        bool ok = false;
        double f1 = 0.0, sd = 0.0, b = 0.0;
        bool has_b = false;
    };

    // signal history
    void store (float sample);
    void designDecimator();
    void copyLast (int count, double* dst) const;
    void updateEnergy();
    double innerTime() const { return static_cast<double> (total_) / fs_; }
    double lagSeconds() const;

    // measurement
    bool yin (int span, double& f0, double& aperiodicity);
    int measure (double f1_guess, double window_s, double band_rel, const std::vector<double>* foreign,
                 bool& curved_any, int& found_count);
    Lock lockin (const double* x, int n, double fc, int length);
    void keepVibratoCandidate (int slot);
    void resolveVibrato (int count);
    double solveVibrato (int slot, double rate, Vibrato* stats) const;
    double spectrumPeak (double lo, double hi, double floor, double lobe_hz, bool& ok);
    Fit fitF1 (const Lock* parts, int count) const;
    bool adaptive (double f_guess, double seg_start, int target, Reading& out);
    int subharmonicFactor (int found, int& strongest) const;
    static bool pitchMoving (const Lock* parts, int count, double& rel, double& rel_sd, double& dt);
    void readingFrom (const Lock* parts, int count, int target, bool overlap, Reading& out) const;

    void fft (std::complex<double>* data, int n);
    void realSpectrum (const double* x, int len, int n, double* mag);

    Config config_;
    double fs_ = 48000.0;    // analysis rate: the physical rate divided by decim_
    double fs_in_ = 48000.0; // physical input rate
    long long in_total_ = 0;

    // Integer downsampling at the input (88.2/96 kHz by 2, 176.4/192 kHz by 4): a linear-phase
    // Kaiser-windowed sinc low-pass delays every frequency alike, so it cannot bias a frequency.
    int decim_ = 1, decim_phase_ = 0, fir_pos_ = 0, group_delay_ = 0;
    std::vector<double> fir_, fir_hist_;
    int yin_n_ = 0, tau_max_ = 0, tau_min_ = 0, yin_fft_ = 0;
    int max_seg_ = 0, max_fft_ = 0;

    std::vector<float> ring_;
    long long total_ = 0;

    // energy / onsets
    int hop_ = 0, span_ = 0;
    long long next_hop_end_ = 0;
    long long hop_index_ = 0;
    std::array<double, 8> db_{};
    int db_count_ = 0;
    double last_onset_ = 0.0;

    // note-mode segment state
    double seg_start_ = 0.0;
    bool has_seg_pitch_ = false;
    double seg_pitch_ = 0.0;

    // per-target foreign partials (k * f of the other targets)
    std::vector<std::vector<double>> foreign_;

    // scratch
    std::vector<std::complex<double>> twiddle_, cbuf_, cbuf2_;
    std::vector<double> seg_, median_, yin_x_, yin_d_, yin_cs_;
    std::vector<double> c1re_, c1im_, c2re_, c2im_;
    std::vector<double> zt_, zamp_, zph_, zw_; // zamp_ holds the weighted residuals of the fits
    mutable std::vector<double> zr_;            // residuals of solveVibrato's final fit
    std::vector<double> vt_, vph_, vw_; // per found_ slot: decimated phase of vibrato candidates
    int zcap_ = 0;
    std::array<Lock, kMaxPartials> found_{};
    bool vib_allowed_ = true;        // false while measuring partials shared with another target
    double moved_cents_per_s_ = 0.0; // set by measure(): the rate if the pitch moved inside its window
    int seg_len_ = 0;
    double seg_power_ = 0.0;         // mean square of the window measure() last used

    // Per instant: the newest 0.5 s copied once, and the last spectra by window length (targets
    // and shorter windows ask for different lengths at the same instant). Results are unchanged.
    static constexpr int kSpecSlots = 8;
    long long seg_total_ = -1;
    int seg_have_ = 0;
    int spec_cap_ = 0, spec_fft_ = 0;
    const double* spec_mag_ = nullptr;
    std::vector<double> spec_store_;
    std::array<long long, kSpecSlots> spec_slot_total_{}, spec_slot_used_{};
    std::array<int, kSpecSlots> spec_slot_len_{}, spec_slot_fft_{};
    std::array<double, kSpecSlots> spec_slot_floor_{};
    long long spec_clock_ = 0;

    Frame frame_;
};

} // namespace diapason
