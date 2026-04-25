#include <anybody/physics_engine.hpp>

namespace anybody {

void PhysicsEngine::compute_accelerations(std::vector<Body>& bodies) {
    // Reset accelerations
    for (auto& b : bodies) {
        b.set_acceleration({0, 0, 0});
    }

    // Compute pairwise gravitational forces
    for (size_t i = 0; i < bodies.size(); ++i) {
        for (size_t j = i + 1; j < bodies.size(); ++j) {
            Vector3 r_vec = bodies[j].position() - bodies[i].position();
            double dist_sq = r_vec.length_sq() + SOFTENING;
            double dist = std::sqrt(dist_sq);
            double force_mag = G_CONST * bodies[i].mass() * bodies[j].mass() / dist_sq;
            Vector3 force_dir = r_vec / dist;

            // F = ma → a = F/m
            bodies[i].set_acceleration(
                bodies[i].acceleration() + force_dir * (force_mag / bodies[i].mass()));
            bodies[j].set_acceleration(
                bodies[j].acceleration() - force_dir * (force_mag / bodies[j].mass()));
        }
    }
}

void PhysicsEngine::step(std::vector<Body>& bodies, double dt) {
    // Velocity Verlet integration:
    // 1. x(t+dt) = x(t) + v(t)*dt + 0.5*a(t)*dt²
    // 2. Compute a(t+dt) from new positions
    // 3. v(t+dt) = v(t) + 0.5*(a(t) + a(t+dt))*dt

    // Save old accelerations
    std::vector<Vector3> old_acc;
    old_acc.reserve(bodies.size());
    for (const auto& b : bodies) {
        old_acc.push_back(b.acceleration());
    }

    // Step 1: Update positions
    for (size_t i = 0; i < bodies.size(); ++i) {
        Vector3 new_pos = bodies[i].position()
                        + bodies[i].velocity() * dt
                        + old_acc[i] * (0.5 * dt * dt);
        bodies[i].set_position(new_pos);
    }

    // Step 2: Compute new accelerations
    compute_accelerations(bodies);

    // Step 3: Update velocities
    for (size_t i = 0; i < bodies.size(); ++i) {
        Vector3 new_vel = bodies[i].velocity()
                        + (old_acc[i] + bodies[i].acceleration()) * (0.5 * dt);
        bodies[i].set_velocity(new_vel);
    }
}

std::vector<std::pair<size_t, size_t>> PhysicsEngine::detect_collisions(
    const std::vector<Body>& bodies) {
    std::vector<std::pair<size_t, size_t>> collisions;
    for (size_t i = 0; i < bodies.size(); ++i) {
        for (size_t j = i + 1; j < bodies.size(); ++j) {
            double dist = bodies[i].position().distance_to(bodies[j].position());
            double min_dist = bodies[i].radius() + bodies[j].radius();
            if (dist < min_dist) {
                collisions.emplace_back(i, j);
            }
        }
    }
    return collisions;
}

} // namespace anybody
