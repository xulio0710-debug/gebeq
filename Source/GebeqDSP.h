#pragma once
// Motor DSP de GEBEQ (sin JUCE, para poder medirlo aparte).
//
// Base documental:
//  - API (ficha del 560): Proportional Q, bandas de octava, +-12 dB, boost y cut
//    idénticos, 12 dB/oct a máximo boost/cut.
//  - Al Davis, diseñador del 560 original (mensaje de 2002 archivado en GroupDIY):
//    cada banda es un RLC serie (girador); la resistencia del potenciómetro baja Q
//    cerca del centro; buscaba que dos bandas contiguas dieran una sola joroba.
//  - Gráfica de la ficha del 560b: forma y Q de las curvas (ver proportionalQ).
//    Se supone 5 dB por división (no está rotulada).
//
// Cada banda es un biquad "matched" (M. Vicanek, 2016): la forma en agudos sigue
// a la curva analógica mejor que con la transformada bilineal, sin latencia.
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>

namespace gebeq
{
constexpr int kNumBands = 7;
constexpr int kMaxChannels = 2;
constexpr double kPi = 3.14159265358979323846;
// Q medido en la gráfica "Proportional Q filters of the 560b" (ficha de API),
// a 2, 4, 6, 8, 10 y 12 dB. El punto de 0 dB es una extrapolación.
inline double proportionalQ (double gainDb)
{
    constexpr double q[] { 0.10, 0.151, 0.240, 0.343, 0.442, 0.550, 0.685 };
    const double x = std::min (std::abs (gainDb), 12.0) / 2.0;
    const int i = std::min ((int) x, 5);
    return q[i] + (x - i) * (q[i + 1] - q[i]);
}
constexpr std::array<double, kNumBands> kFreqs { 250, 500, 1000, 2000, 4000, 8000, 16000 };

struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;

    double magnitudeDb (double w) const
    {
        const auto z = std::polar (1.0, -w);
        return 20.0 * std::log10 (std::abs ((b0 + b1 * z + b2 * z * z) / (1.0 + a1 * z + a2 * z * z)));
    }

    // Campana: H(s) = (s² + sA/Q + 1) / (s² + s/(AQ) + 1). El cut es el inverso
    // exacto del boost, como en el 560.
    static Biquad bell (double freq, double sampleRate, double gainDb, double Q)
    {
        const double A = std::pow (10.0, std::abs (gainDb) / 40.0), G = A * A;
        const double w0 = 2.0 * kPi * freq / sampleRate, d = 1.0 / (2.0 * A * Q);

        Biquad f;
        f.a1 = -2.0 * std::exp (-d * w0) * (d <= 1.0 ? std::cos (std::sqrt (1.0 - d * d) * w0)
                                                     : std::cosh (std::sqrt (d * d - 1.0) * w0));
        f.a2 = std::exp (-2.0 * d * w0);

        const double A0 = std::pow (1.0 + f.a1 + f.a2, 2), A1 = std::pow (1.0 - f.a1 + f.a2, 2),
                     A2 = -4.0 * f.a2;
        const double p1 = std::pow (std::sin (w0 / 2.0), 2), p0 = 1.0 - p1, p2 = 4.0 * p0 * p1;
        const double R1 = (A0 * p0 + A1 * p1 + A2 * p2) * G * G;
        const double R2 = (-A0 + A1 + 4.0 * (p0 - p1) * A2) * G * G;
        const double B0 = A0;
        const double B2 = (R1 - R2 * p1 - B0) / (4.0 * p1 * p1);
        const double B1 = std::max (0.0, R2 + B0 + 4.0 * (p1 - p0) * B2);
        const double W = 0.5 * (std::sqrt (B0) + std::sqrt (B1));
        f.b0 = 0.5 * (W + std::sqrt (std::max (0.0, W * W + B2)));
        f.b1 = 0.5 * (std::sqrt (B0) - std::sqrt (B1));
        f.b2 = -B2 / (4.0 * f.b0);

        if (gainDb < 0.0)
            f = { 1.0 / f.b0, f.a1 / f.b0, f.a2 / f.b0, f.b1 / f.b0, f.b2 / f.b0 };
        return f;
    }

    static Biquad highPass (double freq, double sampleRate)     // Butterworth, 12 dB/oct
    {
        const double w = 2.0 * kPi * freq / sampleRate, c = std::cos (w),
                     alpha = std::sin (w) / std::sqrt (2.0), n = 1.0 + alpha;
        return { (1 + c) / (2 * n), -(1 + c) / n, (1 + c) / (2 * n), -2 * c / n, (1 - alpha) / n };
    }
};

struct State
{
    double s1 = 0, s2 = 0;
    double process (const Biquad& f, double x)     // forma directa II transpuesta
    {
        const double y = f.b0 * x + s1;
        s1 = f.b1 * x - f.a1 * y + s2;
        s2 = f.b2 * x - f.a2 * y;
        return y;
    }
};

class Equalizer
{
public:
    using Gains = std::array<double, kNumBands>;

    // Suma algebraica por frecuencia. Admite valores intermedios y negativos.
    static Gains targets (double low, double mid, double high, double brigth)
    {
        return { -low, -0.3 * low + 0.3 * mid, 0.3 * mid, 0.3 * mid,
                 -0.1 * high, 0.4 * high, brigth };
    }

    void prepare (double newSampleRate) { sampleRate = newSampleRate; reset(); }
    void reset() { for (auto& ch : state) for (auto& s : ch) s = {}; }
    bool isFlat() const { return flat; }

    // Sin memoria dinámica ni bloqueos.
    void setTargets (const Gains& target)
    {
        Gains gain = target, q {};
        flat = true;
        for (int i = 0; i < kNumBands; ++i)
        {
            const auto n = (size_t) i;
            q[n] = proportionalQ (target[n]);
            flat = flat && std::abs (target[n]) < 1.0e-9;
        }

        // Como en el 560: cada banda recibe su posición de "fader" y las curvas
        // se suman. El solapamiento NO se compensa: la respuesta total en un
        // centro incluye lo que aportan las bandas vecinas.
        for (int i = 0; i < kNumBands; ++i) design (i, gain, q);
    }

    double magnitudeDb (double freq) const
    {
        double db = 0.0;
        for (const auto& f : bands) db += f.magnitudeDb (2.0 * kPi * freq / sampleRate);
        return db;
    }

    // Auto Gain: inverso de la potencia media de la curva con ponderación rosa
    // (puntos logarítmicos 40 Hz - 16 kHz). Depende de los ajustes, no del audio,
    // así que no bombea.
    double autoGainDb() const
    {
        if (flat) return 0.0;
        constexpr int points = 48;
        double power = 0.0;
        for (int i = 0; i < points; ++i)
        {
            const double f = std::min (40.0 * std::pow (400.0, i / (points - 1.0)), 0.45 * sampleRate);
            power += std::pow (10.0, magnitudeDb (f) / 10.0);
        }
        return -10.0 * std::log10 (power / points);
    }

    double processSample (int channel, double x)
    {
        for (size_t i = 0; i < kNumBands; ++i)
            x = state[(size_t) channel][i].process (bands[i], x);
        return x;
    }

private:
    bool usable (int i) const { return kFreqs[(size_t) i] < 0.47 * sampleRate; }

    void design (int i, const Gains& gain, const Gains& q)
    {
        const auto n = (size_t) i;
        bands[n] = usable (i) ? Biquad::bell (kFreqs[n], sampleRate, gain[n], q[n]) : Biquad {};
    }

    double sampleRate = 48000.0;
    bool flat = true;
    std::array<Biquad, kNumBands> bands {};
    std::array<std::array<State, kNumBands>, kMaxChannels> state {};
};
}
