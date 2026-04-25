#pragma once

#include <anybody/body.hpp>
#include <vector>

namespace anybody {

/// Physics engine: computes gravitational forces and integrates motion
/// using the Velocity Verlet method.
/// Units: AU, M☉, yr. G = 4π² in this system.
class PhysicsEngine {
public:
    static constexpr double G_CONST = 4.0 * M_PI * M_PI;
    static constexpr double SOFTENING = 1e-6; // Prevent singularity

    /// Compute gravitational accelerations for all bodies
    static void compute_accelerations(std::vector<Body>& bodies);

    /// Perform one Velocity Verlet integration step
    static void step(std::vector<Body>& bodies, double dt);

    /// Detect collisions: return pairs of body indices whose surfaces overlap
    static std::vector<std::pair<size_t, size_t>> detect_collisions(
        const std::vector<Body>& bodies);
};

} // namespace anybody
