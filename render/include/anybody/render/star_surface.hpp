#pragma once

#include <anybody/render/star_color.hpp>
#include <cmath>

namespace anybody {

/// Procedural stellar surface and corona texture generator.
/// Uses layered 3D simplex noise for rich surface detail.
///
/// Rendering is continuous — no hard threshold for close-up activation.
/// Produces:
///   - Multi-octave convection granulation
///   - Temperature-dependent sunspots (larger/darker for cooler stars)
///   - Faculae (bright regions near spots, hotter stars)
///   - Limb darkening with chromatic shift (redder at limb)
///   - Corona rendering (scattered light + streamers)
class StarSurface {
public:
    /// Per-body surface parameters derived from mass/temperature.
    struct Params {
        double spot_threshold;    ///< Noise threshold for spot formation (lower = rarer)
        double spot_darkening;    ///< Brightness reduction in spots
        double granule_scale;     ///< Size of convection granules
        double granule_contrast;  ///< Brightness variation of granules
        double facula_strength;   ///< Faculae brightness boost
        double corona_intensity;  ///< Overall corona brightness
        double corona_color_shift;///< Corona color shift (hotter = bluer)
        double limb_u;            ///< Limb darkening coefficient
    };

    /// Compute surface parameters from stellar mass.
    static Params params_from_mass(double mass_solar);

    /// Compute brightness and color modulation for a point on the stellar surface.
    /// \param cos_theta  cos of angle from surface normal (1 = center, 0 = limb)
    /// \param phi        Azimuthal angle on the surface
    /// \param time       Simulation time for slow evolution
    /// \param seed       Per-body seed (e.g. body ID)
    /// \param params     Per-body surface parameters
    /// \param out_r,out_g,out_b  Color modulation output (1.0 = no change)
    static void compute(double cos_theta, double phi, double time, int seed,
                        const Params& params,
                        double& out_r, double& out_g, double& out_b);

    /// Compute limb darkening factor with optional chromatic coefficient.
    /// I(θ) = 1 - u*(1 - cos(θ))
    static double limb_darkening(double cos_theta, double u = 0.6);

    /// Compute corona brightness and color at a given distance from the star.
    /// \param r_ratio       Distance from star center / star radius (>= 1.0)
    /// \param phi           Azimuthal angle
    /// \param time          Simulation time
    /// \param seed          Per-body seed
    /// \param params        Per-body surface parameters
    /// \param out_r,out_g,out_b  Corona color output (0-1 range)
    static void compute_corona(double r_ratio, double phi, double time, int seed,
                               const Params& params,
                               double& out_r, double& out_g, double& out_b);

    /// Compute smooth blend factor for surface detail visibility.
    /// Returns 0.0 (no detail) to 1.0 (full detail) based on apparent pixel radius.
    static double detail_blend(int pixel_r);

private:
    /// 3D simplex noise implementation
    static double simplex3d(double x, double y, double z);

    /// Fractional Brownian motion (layered simplex noise)
    static double fbm(double x, double y, double z, int octaves, double lacunarity, double gain);

    // Gradient vectors for 3D simplex noise
    static const int grad3[12][3];
    static const int perm[512];
};

} // namespace anybody
