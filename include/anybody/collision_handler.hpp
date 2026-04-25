#pragma once

#include <anybody/body.hpp>
#include <vector>

namespace anybody {

/// Handles collision resolution between celestial bodies.
///
/// Collision criterion:
///   - Compute collision kinetic energy in center-of-mass frame:
///     E_kin = 0.5 * μ * v_rel²  (reduced mass × relative velocity squared)
///   - Compute gravitational binding energy of the merged body:
///     E_bind = 3/5 * G * (m1+m2)² / R_merged
///
/// Decision:
///   - If E_kin < E_bind → Fusion: merge into one body (momentum conserved)
///   - If E_kin >= E_bind → Fragmentation: split into fragments
///
/// Fragmentation rules (deterministic, not random):
///   - The combined body breaks into 2 fragments.
///   - Total mass and momentum are conserved.
///   - Fragment mass ratio determined by energy partition:
///     m1_f / m2_f = (E_kin - E_bind) / E_bind + 1, clamped to [1, 5]
///     (more violent collisions produce more asymmetric fragments)
///   - Fragments are ejected along the collision axis with velocities
///     determined by momentum conservation.
class CollisionHandler {
public:
    /// Resolve all collisions. Modifies the bodies vector in place.
    /// Collisions are processed in the order detected; after each resolution
    /// the list may change (bodies merged or split).
    static void resolve_all(std::vector<Body>& bodies,
                            const std::vector<std::pair<size_t, size_t>>& collisions);

    /// Fuse two bodies into one (momentum conserving)
    static Body fuse(const Body& a, const Body& b);

    /// Fragment two colliding bodies into multiple fragments
    static std::vector<Body> fragment(const Body& a, const Body& b);

    /// Determine whether the collision results in fusion or fragmentation
    static bool should_fragment(const Body& a, const Body& b);
};

} // namespace anybody
