#pragma once

#include <anybody/body.hpp>
#include <anybody/physics_engine.hpp>
#include <anybody/collision_handler.hpp>
#include <vector>
#include <functional>

namespace anybody {

/// Top-level simulation manager.
/// Owns the list of bodies and orchestrates physics + collision each step.
class Simulation {
public:
    Simulation() = default;

    /// Add a body to the simulation
    void add_body(const Body& body);

    /// Remove body by index
    void remove_body(size_t index);

    /// Access all bodies
    const std::vector<Body>& bodies() const { return bodies_; }
    std::vector<Body>& bodies() { return bodies_; }

    /// Current simulation time in years
    double time() const { return time_; }

    /// Advance simulation by dt (years)
    void step(double dt);

    /// Reset simulation
    void reset();

    /// Set a callback invoked when a collision occurs
    using CollisionCallback = std::function<void(const std::vector<Body>&, const std::pair<size_t,size_t>&)>;
    void on_collision(CollisionCallback cb) { collision_cb_ = std::move(cb); }

private:
    std::vector<Body> bodies_;
    double time_ = 0.0;
    CollisionCallback collision_cb_;
};

} // namespace anybody
