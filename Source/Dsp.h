#pragma once
#include <JuceHeader.h>
#include <array>
#include <atomic>
#include <complex>

namespace hq
{
constexpr int numBands = 6;

inline juce::String paramID (int band, const char* suffix) { return "B" + juce::String (band + 1) + "_" + suffix; }

// Biquad normalizado (a0 = 1) en doble precision. Calcularlo no reserva memoria.
struct Coeffs
{
    double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0;

    static Coeffs from (const std::array<double, 6>& c)
    {
        const double n = 1.0 / c[3];
        return { c[0] * n, c[1] * n, c[2] * n, c[4] * n, c[5] * n };
    }

    static double limitFreq (double sr, double f) { return juce::jlimit (20.0, sr * 0.45, f); }

    static Coeffs peak (double sr, double f, double q, double gainDb)
    {
        return from (juce::dsp::IIR::ArrayCoefficients<double>::makePeakFilter (
            sr, limitFreq (sr, f), q, juce::Decibels::decibelsToGain (gainDb)));
    }

    static Coeffs bandPass (double sr, double f, double q)
    {
        return from (juce::dsp::IIR::ArrayCoefficients<double>::makeBandPass (sr, limitFreq (sr, f), q));
    }

    std::complex<double> response (std::complex<double> z1) const // z1 = e^-jw
    {
        const auto z2 = z1 * z1;
        return (b0 + b1 * z1 + b2 * z2) / (1.0 + a1 * z1 + a2 * z2);
    }
};

struct State
{
    double s1 = 0.0, s2 = 0.0;

    double process (const Coeffs& c, double x) noexcept
    {
        const double y = c.b0 * x + s1;
        s1 = c.b1 * x - c.a1 * y + s2;
        s2 = c.b2 * x - c.a2 * y;
        return y;
    }

    void reset() noexcept { s1 = s2 = 0.0; }
    bool quiet() const noexcept { return std::abs (s1) + std::abs (s2) < 1.0e-7; }
    bool finite() const noexcept { return std::isfinite (s1) && std::isfinite (s2); }
};

inline float driveFor (int mode, float amount01)
{
    if (mode == 3) return 1.0f + amount01 * 9.0f;  // Saturation
    if (mode == 2) return 1.0f + amount01 * 2.0f;  // Exciter
    return 1.0f + amount01 * 3.5f;                 // Harmonic
}

// Anillo de muestras audio -> interfaz. Sin mutex ni memoria dinamica.
struct AnalyzerFifo
{
    static constexpr int size = 16384; // potencia de 2, mayor que la ventana FFT
    std::array<std::atomic<float>, size> data {};
    std::atomic<uint32_t> written { 0 };

    void push (const float* l, const float* r, int n) noexcept
    {
        auto w = written.load (std::memory_order_relaxed);
        for (int i = 0; i < n; ++i)
            data[(w++) & (size - 1)].store (0.5f * (l[i] + r[i]), std::memory_order_relaxed);
        written.store (w, std::memory_order_release);
    }

    void copyLatest (float* dest, int n) const noexcept
    {
        auto r = written.load (std::memory_order_acquire) - (uint32_t) n;
        for (int i = 0; i < n; ++i)
            dest[i] = data[(r++) & (size - 1)].load (std::memory_order_relaxed);
    }
};
} // namespace hq
