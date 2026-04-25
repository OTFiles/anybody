#include <anybody/collision_handler.hpp>
#include <algorithm>
#include <cmath>

namespace anybody {

static constexpr double G_CONST = 4.0 * M_PI * M_PI;

bool CollisionHandler::should_fragment(const Body& a, const Body& b) {
    // Relative velocity in center-of-mass frame
    Vector3 v_rel = a.velocity() - b.velocity();
    double v_rel_sq = v_rel.length_sq();

    // Reduced mass
    double mu = (a.mass() * b.mass()) / (a.mass() + b.mass());

    // Collision kinetic energy in COM frame
    double e_kin = 0.5 * mu * v_rel_sq;

    // Gravitational binding energy of the merged body
    double m_total = a.mass() + b.mass();
    double r_merged = Body::compute_radius(m_total);
    double e_bind = 0.6 * G_CONST * m_total * m_total / r_merged;

    return e_kin >= e_bind;
}

Body CollisionHandler::fuse(const Body& a, const Body& b) {
    double m_total = a.mass() + b.mass();

    // Conservation of momentum
    Vector3 new_vel = (a.velocity() * a.mass() + b.velocity() * b.mass()) / m_total;

    // Center of mass position
    Vector3 new_pos = (a.position() * a.mass() + b.position() * b.mass()) / m_total;

    return Body(m_total, new_pos, new_vel);
}

std::vector<Body> CollisionHandler::fragment(const Body& a, const Body& b) {
    double m_total = a.mass() + b.mass();
    Vector3 v_cm = (a.velocity() * a.mass() + b.velocity() * b.mass()) / m_total;
    Vector3 pos_cm = (a.position() * a.mass() + b.position() * b.mass()) / m_total;

    // Collision axis: direction from a to b
    Vector3 axis = (b.position() - a.position()).normalized();
    if (axis.length() < 1e-12) {
        axis = {1, 0, 0}; // Fallback axis
    }

    // Relative velocity
    Vector3 v_rel = a.velocity() - b.velocity();
    double v_rel_mag = v_rel.length();

    // Compute energy ratio to determine mass partition
    double mu = (a.mass() * b.mass()) / m_total;
    double e_kin = 0.5 * mu * v_rel_mag * v_rel_mag;
    double r_merged = Body::compute_radius(m_total);
    double e_bind = 0.6 * G_CONST * m_total * m_total / r_merged;

    // Mass ratio: more violent → more asymmetric, clamped to [1, 5]
    double ratio = std::min(5.0, std::max(1.0, (e_kin / e_bind - 1.0) + 1.0));
    // m1/m2 = ratio → m1 = ratio * m2, m1 + m2 = m_total
    double m2 = m_total / (ratio + 1.0);
    double m1 = m_total - m2;

    // Ejection velocity from momentum conservation in COM frame:
    // m1 * v1_eject + m2 * v2_eject = 0
    // KE_eject = excess energy = E_kin - E_bind (if positive)
    double excess = std::max(0.0, e_kin - e_bind);
    // 0.5 * m1 * v1² + 0.5 * m2 * v2² = excess
    // with m2 * v2 = m1 * v1 (momentum):
    // v1 = sqrt(2 * excess * m2 / (m1 * m_total))
    double v1_mag = 0.0;
    if (m1 > 0 && m_total > 0) {
        v1_mag = std::sqrt(2.0 * excess * m2 / (m1 * m_total));
    }
    double v2_mag = 0.0;
    if (m2 > 0) {
        v2_mag = (m1 / m2) * v1_mag;
    }

    // Separate fragments along the collision axis, offset by their radii
    double r1 = Body::compute_radius(m1);
    double r2 = Body::compute_radius(m2);

    Vector3 pos1 = pos_cm - axis * (r1 + r2 + 0.01) * 0.5;
    Vector3 pos2 = pos_cm + axis * (r1 + r2 + 0.01) * 0.5;

    Vector3 vel1 = v_cm - axis * v1_mag;
    Vector3 vel2 = v_cm + axis * v2_mag;

    return {Body(m1, pos1, vel1), Body(m2, pos2, vel2)};
}

void CollisionHandler::resolve_all(std::vector<Body>& bodies,
                                   const std::vector<std::pair<size_t, size_t>>& collisions) {
    if (collisions.empty()) return;

    // Track which body indices have been consumed (merged/fragmented)
    std::vector<bool> consumed(bodies.size(), false);
    std::vector<Body> new_bodies;

    for (const auto& [i, j] : collisions) {
        if (consumed[i] || consumed[j]) continue;

        if (should_fragment(bodies[i], bodies[j])) {
            auto fragments = fragment(bodies[i], bodies[j]);
            for (auto& f : fragments) {
                new_bodies.push_back(std::move(f));
            }
        } else {
            new_bodies.push_back(fuse(bodies[i], bodies[j]));
        }

        consumed[i] = true;
        consumed[j] = true;
    }

    // Keep unconsumed bodies
    for (size_t i = 0; i < bodies.size(); ++i) {
        if (!consumed[i]) {
            new_bodies.push_back(std::move(bodies[i]));
        }
    }

    bodies = std::move(new_bodies);
}

} // namespace anybody
