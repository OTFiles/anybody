#include <anybody/render/star_color.hpp>
#include <algorithm>
#include <cmath>

namespace anybody {

double StarColor::mass_to_temperature(double mass_solar) {
    // Main-sequence mass-effective temperature relation.
    // Approximate piecewise mapping based on HR diagram:
    //   M < 0.3  → ~3000 K  (M-type red dwarf)
    //   0.3-0.8  → ~4000 K  (K-type orange)
    //   0.8-1.0  → ~5800 K  (G-type yellow, like Sun)
    //   1.0-1.5  → ~6800 K  (F-type white-yellow)
    //   1.5-3.0  → ~10000 K (A/B-type blue-white)
    //   > 3.0    → ~30000 K (O-type blue giant)
    //
    // We use a smooth log-log interpolation through these anchor points.

    if (mass_solar <= 0.08) return 2500.0;

    // Anchor points: (log10(mass), log10(temp))
    static const double anchors[][2] = {
        {0.08, 2500},
        {0.3,  3300},
        {0.5,  3800},
        {0.8,  5100},
        {1.0,  5780},
        {1.2,  6400},
        {1.5,  7300},
        {2.0,  8800},
        {3.0,  11000},
        {5.0,  15000},
        {10.0, 25000},
        {30.0, 42000},
    };

    double lm = std::log10(std::max(mass_solar, 0.08));

    // Find surrounding anchor points
    for (int i = 0; i < 11; ++i) {
        double lm0 = std::log10(anchors[i][0]);
        double lm1 = std::log10(anchors[i + 1][0]);
        double lt0 = std::log10(anchors[i][1]);
        double lt1 = std::log10(anchors[i + 1][1]);

        if (lm <= lm1 || i == 10) {
            // Linear interpolation in log-log space
            double t = (lm - lm0) / (lm1 - lm0);
            t = std::clamp(t, 0.0, 1.0);
            double lt = lt0 + t * (lt1 - lt0);
            return std::pow(10.0, lt);
        }
    }

    return 42000.0;
}

StarColor StarColor::temperature_to_rgb(double temp_kelvin) {
    // Tanner Helland blackbody approximation
    // http://www.tannerhelland.com/4435/convert-temperature-rgb-algorithm/
    double t = temp_kelvin / 100.0;

    // Red
    double r;
    if (t <= 66) {
        r = 255.0;
    } else {
        r = 329.698727446 * std::pow(t - 60, -0.1332047592);
        r = std::clamp(r, 0.0, 255.0);
    }

    // Green
    double g;
    if (t <= 66) {
        g = 99.4708025861 * std::log(t) - 161.1195681661;
        g = std::clamp(g, 0.0, 255.0);
    } else {
        g = 288.1221695283 * std::pow(t - 60, -0.0755148492);
        g = std::clamp(g, 0.0, 255.0);
    }

    // Blue
    double b;
    if (t >= 66) {
        b = 255.0;
    } else if (t <= 19) {
        b = 0.0;
    } else {
        b = 138.5177312231 * std::log(t - 10) - 305.0447927307;
        b = std::clamp(b, 0.0, 255.0);
    }

    return {
        static_cast<uint8_t>(std::round(r)),
        static_cast<uint8_t>(std::round(g)),
        static_cast<uint8_t>(std::round(b))
    };
}

StarColor StarColor::from_mass(double mass_solar) {
    double temp = mass_to_temperature(mass_solar);
    return temperature_to_rgb(temp);
}

} // namespace anybody
