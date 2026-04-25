#pragma once

#include <cstdint>

namespace anybody {

/// Maps stellar mass (in solar masses) to RGB color using
/// the main-sequence mass-temperature relation and blackbody
/// radiation approximation (Tanner Helland algorithm).
struct StarColor {
    uint8_t r, g, b;

    /// Compute star color from mass.
    /// Uses mass→effective temperature→RGB (blackbody approximation).
    static StarColor from_mass(double mass_solar);

    /// Convert color temperature (Kelvin) to RGB.
    /// Implements the Tanner Helland blackbody approximation.
    static StarColor temperature_to_rgb(double temp_kelvin);

    /// Map mass (solar masses) to effective temperature (Kelvin).
    /// Based on main-sequence HR diagram.
    static double mass_to_temperature(double mass_solar);
};

} // namespace anybody
