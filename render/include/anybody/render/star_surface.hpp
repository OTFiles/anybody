#pragma once

#include <cmath>

namespace anybody {

/// Procedural stellar surface texture generator.
/// Uses 3D simplex noise for surface detail.
///
/// Activated when the camera is close to a star (distance < 5× radius).
/// Produces:
///   - Convection cells (large-scale bright regions)
///   - Dark spots / sunspots (low noise values)
///   - Limb darkening
class StarSurface {
public:
    /// Compute brightness modulation for a point on the stellar surface.
    /// \param theta  Polar angle from surface normal (0 = center, pi/2 = limb)
    /// \param phi    Azimuthal angle on the surface
    /// \param time   Simulation time for slow evolution
    /// \param seed   Per-body seed (e.g. body ID)
    /// \return Brightness multiplier [0.0, 1.0+], 1.0 = no change
    static double compute(double theta, double phi, double time, int seed);

    /// Compute limb darkening factor.
    /// I(θ) = 1 - u*(1 - cos(θ)), where u is the darkening coefficient.
    /// \param cos_theta  cos of angle from surface normal
    /// \param u          Limb darkening coefficient (typical ~0.6)
    static double limb_darkening(double cos_theta, double u = 0.6);

private:
    /// 3D simplex noise implementation
    static double simplex3d(double x, double y, double z);

    // Gradient vectors for 3D simplex noise
    static const int grad3[12][3];
    static const int perm[512];
};

} // namespace anybody
