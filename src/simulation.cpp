#include <anybody/simulation.hpp>

namespace anybody {

void Simulation::add_body(const Body& body) {
    bodies_.push_back(body);
}

void Simulation::remove_body(size_t index) {
    if (index < bodies_.size()) {
        bodies_.erase(bodies_.begin() + static_cast<ptrdiff_t>(index));
    }
}

void Simulation::step(double dt) {
    // 1. Compute initial accelerations if first step
    if (time_ == 0.0) {
        PhysicsEngine::compute_accelerations(bodies_);
    }

    // 2. Integrate motion
    PhysicsEngine::step(bodies_, dt);

    // 3. Detect collisions
    auto collisions = PhysicsEngine::detect_collisions(bodies_);

    // 4. Notify callback
    if (collision_cb_ && !collisions.empty()) {
        for (const auto& pair : collisions) {
            collision_cb_(bodies_, pair);
        }
    }

    // 5. Resolve collisions
    CollisionHandler::resolve_all(bodies_, collisions);

    time_ += dt;
}

void Simulation::reset() {
    bodies_.clear();
    time_ = 0.0;
}

} // namespace anybody
