#pragma once

#include <JuceHeader.h>
#include <array>
#include <cmath>
#include <complex>
#include <vector>

namespace Hellgate
{

static constexpr int kNumWavetables = 24;
static constexpr int kWtFrames      = 8;
static constexpr int kWtMipLevels   = 9;
static constexpr int kWtSize        = 1024; // 1024-pt radix-2 FFT: up to 384 crisp harmonics even on C1/C2 bass!

inline const juce::StringArray& getWavetableNames()
{
    static const juce::StringArray names {
        "01: [VA] Analog Saw",
        "02: [VA] Analog PWM Pulse",
        "03: [VA] Warm Tri -> Saw",
        "04: [VA] JP-8000 Hypersaw",
        "05: [VA] Acid 303 Saw->Sq",
        "06: [WT] Gothic Pipe Organ",
        "07: [WT] Mystical Choir",
        "08: [VA] Classic Hard-Sync",
        "09: [WT] Cyber Frost Pad",
        "10: [WT] Dark Metal Bell",
        "11: [WT] Brutal Saw-Fold",
        "12: [VA] Hollow Square",
        "13: [WT] Dark Vowel Growl",
        "14: [VA] Hollow Dark Bass",
        "15: [VA] Deep Reese Saw",
        "16: [WT] Woody Odd Bass",
        "17: [WT] Bowed Dark Strings",
        "18: [WT] Haunting Ghost",
        "19: [WT] Digital Cold Buzz",
        "20: [VA] Sub-Monster Pulse",
        "21: [WT] Resonant Spectral",
        "22: [WT] Cold Quantized",
        "23: [WT] Dark Brass Swell",
        "24: [WT] Sine -> Warm Fold"
    };
    return names;
}

inline const juce::StringArray& getWarpModeNames()
{
    static const juce::StringArray w {
        "Clean",
        "Sync",
        "Bend +",
        "Bend -",
        "Mirror",
        "Asym / PWM",
        "FM (OSC2)"
    };
    return w;
}

//==============================================================================
// Bandlimited Mipmapped Wavetable Bank (Serum / Surge XT Architecture)
// Generates 24 x 8 frames x 8 mip levels = 1,536 alias-free tables via radix-2 FFT!
//==============================================================================
class WavetableBank
{
public:
    static const WavetableBank& getInstance()
    {
        static const WavetableBank instance;
        return instance;
    }

    // Lookup bandlimited sample with smooth mipmap + frame interpolation
    inline float lookup (int tableIdx, float framePos01, double phase01, double freqInc) const noexcept
    {
        const int ti = juce::jlimit (0, kNumWavetables - 1, tableIdx);
        const float fp = juce::jlimit (0.0f, 1.0f, framePos01) * static_cast<float> (kWtFrames - 1);
        const int f0 = juce::jlimit (0, kWtFrames - 2, static_cast<int> (fp));
        const int f1 = f0 + 1;
        const float ff = fp - static_cast<float> (f0);

        // Choose bandlimited mip level based on phase increment (maxH <= 0.46 / freqInc)
        const double maxH = 0.46 / juce::jmax (1e-5, freqInc);
        // Mip 0=384, 1=256, 2=128, 3=64, 4=32, 5=16, 6=8, 7=4, 8=2 harmonics
        const double mipF = juce::jlimit (0.0, static_cast<double> (kWtMipLevels - 1),
                                          9.0 - std::log2 (juce::jmax (2.0, maxH)));
        const int m0 = juce::jlimit (0, kWtMipLevels - 1, static_cast<int> (mipF));
        const int m1 = juce::jmin (kWtMipLevels - 1, m0 + 1);
        const float mf = static_cast<float> (mipF - static_cast<double> (m0));

        const double ph = phase01 - std::floor (phase01);
        const float pos = static_cast<float> (ph * static_cast<double> (kWtSize));
        const int i0 = static_cast<int> (pos) & (kWtSize - 1);
        const int i1 = (i0 + 1) & (kWtSize - 1);
        const float frac = pos - std::floor (pos);

        auto readOne = [&] (int fr, int mip) noexcept -> float
        {
            const float* tbl = data[static_cast<size_t> (ti)][static_cast<size_t> (fr)][static_cast<size_t> (mip)].data();
            return tbl[i0] + frac * (tbl[i1] - tbl[i0]);
        };

        const float a0 = readOne (f0, m0);
        const float a1 = readOne (f1, m0);
        const float s0 = a0 + ff * (a1 - a0);
        if (m0 == m1 || mf < 0.001f) return s0;

        const float b0 = readOne (f0, m1);
        const float b1 = readOne (f1, m1);
        const float s1 = b0 + ff * (b1 - b0);
        return s0 + mf * (s1 - s0);
    }

private:
    using FrameData = std::array<float, kWtSize>;
    using MipSet    = std::array<FrameData, kWtMipLevels>;
    using TableSet  = std::array<MipSet, kWtFrames>;
    std::array<TableSet, kNumWavetables> data {};

    static void fftInPlace (std::array<std::complex<double>, kWtSize>& x, bool inverse)
    {
        constexpr int N = kWtSize;
        for (int i = 1, j = 0; i < N; ++i)
        {
            int bit = N >> 1;
            for (; j & bit; bit >>= 1) j ^= bit;
            j ^= bit;
            if (i < j) std::swap (x[static_cast<size_t> (i)], x[static_cast<size_t> (j)]);
        }
        for (int len = 2; len <= N; len <<= 1)
        {
            const double ang = (inverse ? 2.0 : -2.0) * juce::MathConstants<double>::pi / static_cast<double> (len);
            const std::complex<double> wlen (std::cos (ang), std::sin (ang));
            for (int i = 0; i < N; i += len)
            {
                std::complex<double> w (1.0, 0.0);
                for (int j = 0; j < len / 2; ++j)
                {
                    const auto u = x[static_cast<size_t> (i + j)];
                    const auto v = x[static_cast<size_t> (i + j + len / 2)] * w;
                    x[static_cast<size_t> (i + j)]           = u + v;
                    x[static_cast<size_t> (i + j + len / 2)] = u - v;
                    w *= wlen;
                }
            }
        }
        if (inverse)
            for (auto& c : x) c /= static_cast<double> (N);
    }

    static void buildMipLevelsFromSpectrum (const std::array<std::complex<double>, kWtSize>& fullSpec, MipSet& outMips)
    {
        static constexpr int kMaxH[kWtMipLevels] = { 384, 256, 128, 64, 32, 16, 8, 4, 2 };
        double scale = 1.0;

        for (int m = 0; m < kWtMipLevels; ++m)
        {
            std::array<std::complex<double>, kWtSize> spec {};
            const int mh = kMaxH[m];
            for (int h = 1; h <= mh; ++h)
            {
                // Gentle Gibbs-free raised-cosine rolloff on upper 15% of harmonics
                double win = 1.0;
                if (mh >= 8 && h > static_cast<int> (mh * 0.85))
                {
                    const double r = static_cast<double> (h - mh * 0.85) / static_cast<double> (mh * 0.15 + 1.0);
                    win = 0.5 * (1.0 + std::cos (juce::MathConstants<double>::pi * juce::jlimit (0.0, 1.0, r)));
                }
                spec[static_cast<size_t> (h)]           = fullSpec[static_cast<size_t> (h)] * win;
                spec[static_cast<size_t> (kWtSize - h)] = std::conj (spec[static_cast<size_t> (h)]);
            }
            fftInPlace (spec, true);

            if (m == 0)
            {
                // RMS-normalize every wavetable frame to constant perceived loudness (target RMS = 0.62)
                // with a peak guard (max peak <= 1.32) so spiky/narrow waves have full DS Thorn / Serum punch!
                double sumSq = 0.0;
                double peak = 0.0;
                for (int i = 0; i < kWtSize; ++i)
                {
                    const double v = spec[static_cast<size_t> (i)].real();
                    sumSq += v * v;
                    peak = juce::jmax (peak, std::abs (v));
                }
                const double rms = std::sqrt (sumSq / static_cast<double> (kWtSize));
                if (rms > 1e-6 && peak > 1e-6)
                    scale = juce::jmin (0.62 / rms, 1.32 / peak);
                else
                    scale = 1.0;
            }
            for (int i = 0; i < kWtSize; ++i)
                outMips[static_cast<size_t> (m)][static_cast<size_t> (i)] = static_cast<float> (spec[static_cast<size_t> (i)].real() * scale);
        }
    }

    static void buildFromTimeDomain (const std::function<double (double)>& fn, MipSet& outMips)
    {
        std::array<std::complex<double>, kWtSize> buf {};
        for (int i = 0; i < kWtSize; ++i)
        {
            const double ph = static_cast<double> (i) / static_cast<double> (kWtSize);
            buf[static_cast<size_t> (i)] = std::complex<double> (fn (ph), 0.0);
        }
        fftInPlace (buf, false);
        buf[0] = 0.0; // Strictly zero DC
        buildMipLevelsFromSpectrum (buf, outMips);
    }

    static void buildFromHarmonics (const std::function<std::complex<double> (int)>& hFn, MipSet& outMips)
    {
        std::array<std::complex<double>, kWtSize> spec {};
        for (int h = 1; h <= 384; ++h)
        {
            const auto c = hFn (h);
            spec[static_cast<size_t> (h)]           = c * (static_cast<double> (kWtSize) * 0.5);
            spec[static_cast<size_t> (kWtSize - h)] = std::conj (spec[static_cast<size_t> (h)]);
        }
        buildMipLevelsFromSpectrum (spec, outMips);
    }

    WavetableBank()
    {
        constexpr double twoPi = juce::MathConstants<double>::twoPi;

        for (int ti = 0; ti < kNumWavetables; ++ti)
        {
            for (int fr = 0; fr < kWtFrames; ++fr)
            {
                const double t = static_cast<double> (fr) / static_cast<double> (kWtFrames - 1);
                auto& mips = data[static_cast<size_t> (ti)][static_cast<size_t> (fr)];

                if (ti == 0) // 01: Analog Classic Saw (crisp, brilliant Virus/Sylenth1 saw -> rich dual saw!)
                {
                    buildFromHarmonics ([t] (int h)
                    {
                        const double base = 1.0 / std::pow (static_cast<double> (h), 0.94 - t * 0.08);
                        const double warm = std::exp (-static_cast<double> (h) * (0.005 * (1.0 - t * 0.85)));
                        const double dual = (h % 2 == 0) ? (1.0 + t * 0.35) : 1.0;
                        return std::complex<double> (0.0, -base * warm * dual);
                    }, mips);
                }
                else if (ti == 1) // 02: Analog PWM Pulse (50% square -> 8% icy thin pulse)
                {
                    const double pw = 0.50 - t * 0.42;
                    buildFromHarmonics ([pw] (int h)
                    {
                        const double a = std::sin (juce::MathConstants<double>::pi * static_cast<double> (h) * pw) / static_cast<double> (h);
                        return std::complex<double> (a, 0.0);
                    }, mips);
                }
                else if (ti == 2) // 03: Warm Tri -> Saw
                {
                    buildFromHarmonics ([t] (int h)
                    {
                        const double tri = (h % 2 == 1) ? ((((h - 1) / 2) % 2 == 0 ? 1.0 : -1.0) / static_cast<double> (h * h)) : 0.0;
                        const double saw = 1.0 / static_cast<double> (h);
                        return std::complex<double> (0.0, -(tri * (1.0 - t) * 1.6 + saw * t * 0.9));
                    }, mips);
                }
                else if (ti == 3) // 04: Hyper-Edge Saw (razor-sharp supersaw harmonic tilt)
                {
                    buildFromHarmonics ([t] (int h)
                    {
                        const double tilt = std::pow (static_cast<double> (h), -0.82 + t * 0.22);
                        const double ph = static_cast<double> (h) * t * 0.45;
                        return std::complex<double> (std::sin (ph) * tilt, -std::cos (ph) * tilt);
                    }, mips);
                }
                else if (ti == 4) // 05: Acid 303 Saw -> Hollow 303 Transistor Square
                {
                    buildFromTimeDomain ([t, twoPi] (double ph)
                    {
                        const double saw = 2.0 * ph - 1.0;
                        const double sq  = std::tanh (std::sin (ph * twoPi - 0.22) * 5.5 + (ph < 0.44 ? 1.2 : -1.2)) * 0.92;
                        return saw * (1.0 - t) + sq * t;
                    }, mips);
                }
                else if (ti == 5) // 06: Gothic Pipe Organ (cathedral drawbars)
                {
                    buildFromHarmonics ([t] (int h)
                    {
                        double a = 0.0;
                        if (h == 1) a = 1.0;
                        else if (h == 2) a = 0.72 + t * 0.20;
                        else if (h == 3) a = 0.45 + t * 0.35;
                        else if (h == 4) a = 0.38 + t * 0.35;
                        else if (h == 6) a = 0.22 + t * 0.42;
                        else if (h == 8) a = 0.14 + t * 0.38;
                        else if (h == 12) a = t * 0.30;
                        else if (h == 16) a = t * 0.22;
                        else if (h <= 24 && h % 2 == 0) a = t * 0.10 / std::sqrt (static_cast<double> (h));
                        return std::complex<double> (0.0, -a);
                    }, mips);
                }
                else if (ti == 6) // 07: Mystical Choir (OO -> OH -> AH -> EH -> EE)
                {
                    const double f1 = 2.2 + t * 4.5;
                    const double f2 = 6.5 + t * 14.0;
                    const double f3 = 18.0 + t * 10.0;
                    buildFromHarmonics ([f1, f2, f3] (int h)
                    {
                        const double dh = static_cast<double> (h);
                        const double g1 = std::exp (-0.28 * (dh - f1) * (dh - f1));
                        const double g2 = std::exp (-0.10 * (dh - f2) * (dh - f2)) * 0.72;
                        const double g3 = std::exp (-0.05 * (dh - f3) * (dh - f3)) * 0.38;
                        const double fund = (h == 1 ? 0.55 : 0.0);
                        return std::complex<double> (0.0, -(fund + g1 + g2 + g3) / std::pow (dh, 0.35));
                    }, mips);
                }
                else if (ti == 7) // 08: Spectral Ice Glass (crystalline cold digital shimmer)
                {
                    buildFromHarmonics ([t] (int h)
                    {
                        double a = 0.0;
                        if (h == 1) a = 1.0 - t * 0.25;
                        else if (h == 3 || h == 7 || h == 11 || h == 15 || h == 21 || h == 29 || h == 37)
                            a = (0.35 + t * 0.65) / std::pow (static_cast<double> (h), 0.55);
                        else if (h == 2 || h == 5 || h == 9)
                            a = (1.0 - t) * 0.25 / static_cast<double> (h);
                        return std::complex<double> (a * 0.3, -a);
                    }, mips);
                }
                else if (ti == 8) // 09: Cyber Frost Pad (warm core + icy glassy halo)
                {
                    buildFromHarmonics ([t] (int h)
                    {
                        const double dh = static_cast<double> (h);
                        const double core = (h <= 4) ? (1.0 / dh) : 0.0;
                        const double iceCenter = 9.0 + t * 18.0;
                        const double halo = std::exp (-0.04 * (dh - iceCenter) * (dh - iceCenter)) * (0.28 + t * 0.45) * (h % 2 == 1 ? 1.0 : 0.35);
                        return std::complex<double> (halo * 0.4, -(core + halo));
                    }, mips);
                }
                else if (ti == 9) // 10: Dark Metal Bell (cold eerie chime -> industrial steel)
                {
                    buildFromTimeDomain ([t, twoPi] (double ph)
                    {
                        const double w = ph * twoPi;
                        const double idx = 0.8 + t * 4.2;
                        return std::sin (w + idx * std::sin (w * 3.0)) * 0.65 + std::sin (w * 2.0 + idx * 0.7 * std::sin (w * 7.0)) * 0.35;
                    }, mips);
                }
                else if (ti == 10) // 11: Brutal Saw-Fold (bandlimited Aggrotech wavefolded saw!)
                {
                    buildFromTimeDomain ([t] (double ph)
                    {
                        const double saw = 2.0 * ph - 1.0;
                        return std::sin (saw * (1.5 + t * 6.5));
                    }, mips);
                }
                else if (ti == 11) // 12: Razor Hard-Sync (bandlimited sweeping sync harmonics!)
                {
                    const double ratio = 1.0 + t * 5.5;
                    buildFromTimeDomain ([ratio] (double ph)
                    {
                        const double sp = std::fmod (ph * ratio, 1.0);
                        const double win = 0.5 * (1.0 - std::cos (juce::MathConstants<double>::twoPi * ph));
                        return (2.0 * sp - 1.0) * (0.35 + 0.65 * win);
                    }, mips);
                }
                else if (ti == 12) // 13: Dark Vowel Growl
                {
                    const double c1 = 3.0 + t * 9.0;
                    const double c2 = 11.0 + t * 16.0;
                    buildFromHarmonics ([c1, c2] (int h)
                    {
                        const double dh = static_cast<double> (h);
                        const double base = 0.5 / dh;
                        const double peak = std::exp (-0.14 * (dh - c1) * (dh - c1)) * 0.95
                                          + std::exp (-0.06 * (dh - c2) * (dh - c2)) * 0.65;
                        return std::complex<double> (0.0, -(base + peak / std::sqrt (dh)));
                    }, mips);
                }
                else if (ti == 13) // 14: Industrial Iron (cold steel FM clang)
                {
                    buildFromTimeDomain ([t, twoPi] (double ph)
                    {
                        const double w = ph * twoPi;
                        const double m1 = std::sin (w * 5.0) * (1.0 + t * 3.8);
                        const double m2 = std::sin (w * 9.0) * (0.5 + t * 2.5);
                        return std::tanh (std::sin (w + m1) * 0.7 + std::sin (w * 2.0 + m2) * 0.45);
                    }, mips);
                }
                else if (ti == 14) // 15: Sub-Monster Hybrid (massive low + crisp top buzz)
                {
                    buildFromHarmonics ([t] (int h)
                    {
                        const double dh = static_cast<double> (h);
                        if (h == 1) return std::complex<double> (0.0, -1.0);
                        if (h == 2) return std::complex<double> (0.0, -(0.35 + t * 0.35));
                        if (h == 3) return std::complex<double> (0.0, -(0.22 + t * 0.30));
                        const double buzz = (h <= 24) ? (t * 0.48 / std::pow (dh, 0.85)) : 0.0;
                        return std::complex<double> (0.0, -buzz);
                    }, mips);
                }
                else if (ti == 15) // 16: Hollow Dark Bass (woody odd harmonics)
                {
                    buildFromHarmonics ([t] (int h)
                    {
                        if (h % 2 == 0) return std::complex<double> (0.0, -(t * 0.14 / static_cast<double> (h)));
                        const double a = std::pow (static_cast<double> (h), -(1.35 - t * 0.45));
                        return std::complex<double> (0.0, -a);
                    }, mips);
                }
                else if (ti == 16) // 17: Bowed Dark Strings
                {
                    buildFromHarmonics ([t] (int h)
                    {
                        const double dh = static_cast<double> (h);
                        const double saw = 1.0 / dh;
                        const double bow = 0.65 + 0.35 * std::sin (dh * (0.8 + t * 0.9));
                        const double tilt = std::exp (-dh * (0.06 - t * 0.04));
                        return std::complex<double> (0.0, -saw * bow * tilt);
                    }, mips);
                }
                else if (ti == 17) // 18: Haunting Ghost (ethereal dark vocal whisper)
                {
                    buildFromHarmonics ([t] (int h)
                    {
                        const double dh = static_cast<double> (h);
                        if (h == 1) return std::complex<double> (0.0, -0.85);
                        const double g1 = std::exp (-0.18 * (dh - (4.0 + t * 5.0)) * (dh - (4.0 + t * 5.0))) * 0.55;
                        const double g2 = std::exp (-0.06 * (dh - (15.0 + t * 12.0)) * (dh - (15.0 + t * 12.0))) * 0.42;
                        return std::complex<double> (g2 * 0.3, -(g1 + g2));
                    }, mips);
                }
                else if (ti == 18) // 19: Digital Cold Buzz (comb-notched cold saw)
                {
                    buildFromHarmonics ([t] (int h)
                    {
                        const double dh = static_cast<double> (h);
                        const double comb = std::abs (std::cos (dh * (0.35 + t * 0.75)));
                        return std::complex<double> (0.0, -(comb / std::pow (dh, 0.78)));
                    }, mips);
                }
                else if (ti == 19) // 20: Deep Reese Cluster
                {
                    buildFromHarmonics ([t] (int h)
                    {
                        const double dh = static_cast<double> (h);
                        const double a = 1.0 / std::pow (dh, 0.92);
                        const double ph = dh * dh * (0.08 + t * 0.42);
                        return std::complex<double> (std::sin (ph) * a, -std::cos (ph) * a);
                    }, mips);
                }
                else if (ti == 20) // 21: Resonant Spectral Sweep
                {
                    const double peakH = 2.0 + t * 22.0;
                    buildFromHarmonics ([peakH] (int h)
                    {
                        const double dh = static_cast<double> (h);
                        const double res = std::exp (-0.25 * (dh - peakH) * (dh - peakH)) * 1.4;
                        return std::complex<double> (0.0, -(0.45 / dh + res / std::sqrt (dh)));
                    }, mips);
                }
                else if (ti == 21) // 22: Cold Quantized (bandlimited digital steps)
                {
                    const double q = 14.0 - t * 11.0; // 14 levels down to 3 icy steps
                    buildFromTimeDomain ([q, twoPi] (double ph)
                    {
                        const double s = std::sin (ph * twoPi) * 0.6 + (2.0 * ph - 1.0) * 0.4;
                        return std::round (s * q) / q;
                    }, mips);
                }
                else if (ti == 22) // 23: Dark Brass Swell
                {
                    buildFromHarmonics ([t] (int h)
                    {
                        const double dh = static_cast<double> (h);
                        const double cutoff = 3.0 + t * 18.0;
                        const double env = 1.0 / (1.0 + std::pow (dh / cutoff, 2.5));
                        return std::complex<double> (0.0, -(env / std::pow (dh, 0.75)));
                    }, mips);
                }
                else // 24: Sine -> Warm Fold
                {
                    buildFromTimeDomain ([t, twoPi] (double ph)
                    {
                        const double s = std::sin (ph * twoPi);
                        return std::sin (s * (1.0 + t * 4.2)) + std::tanh (s * (1.0 + t * 3.0)) * 0.35;
                    }, mips);
                }
            }
        }
    }
};

} // namespace Hellgate
