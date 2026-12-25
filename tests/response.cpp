// g++ -std=c++17 -O2 tests/response.cpp -o response && ./response
#include "../Source/GebeqDSP.h"
#include <cstdio>
using namespace gebeq;

int main()
{
    // Banda digital frente a la analógica ajustada a la gráfica.
    for (double sr : { 44100.0, 48000.0, 96000.0 })
        for (size_t i = 0; i < kNumBands; ++i)
        {
            double worst = 0.0;
            for (double db = -12; db <= 12; db += 1)
            {
                const auto f = Biquad::bell (kFreqs[i], sr, db, proportionalQ (db));
                const double A = std::pow (10.0, db / 40.0), Q = proportionalQ (db);
                for (double hz = 20; hz < std::min (20000.0, 0.45 * sr); hz *= 1.05)
                {
                    const std::complex<double> s (0.0, hz / kFreqs[i]);
                    const double analog = 20 * std::log10 (std::abs ((s * s + s * (A / Q) + 1.0) / (s * s + s / (A * Q) + 1.0)));
                    worst = std::max (worst, std::abs (f.magnitudeDb (2 * kPi * hz / sr) - analog));
                }
            }
            std::printf ("%6.0f Hz / banda %5.0f: desviacion max %.2f dB\n", sr, kFreqs[i], worst);
        }

    std::printf ("\nRespuesta total en los centros (48 kHz)\n");
    Equalizer eq; eq.prepare (48000);
    for (auto s : { std::array<double,4>{12,0,0,0}, {0,12,0,0}, {0,0,12,0}, {0,0,0,12} })
    {
        eq.setTargets (Equalizer::targets (s[0], s[1], s[2], s[3]));
        std::printf ("%2g %2g %2g %2g:", s[0], s[1], s[2], s[3]);
        for (double f : kFreqs) std::printf (" %+6.2f", eq.magnitudeDb (f));
        std::printf ("  auto %+.2f\n", eq.autoGainDb());
    }
}
