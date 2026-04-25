#pragma once

#include <anybody/vector3.hpp>
#include <cmath>
#include <iostream>
#include <string>

namespace anybody {

/// Celestial body with mass-radius relation R = k * M^0.57
/// Units: AU (position), solar masses (mass), years (time)
class Body {
public:
    /// Mass-radius coefficient.
    /// For R = k * M^0.57, k = 1.0 means 1 M☉ → 1 AU radius (exaggerated for visibility).
    /// In reality solar radius ~ 0.00465 AU, but we scale up for simulation visibility.
    static constexpr double RADIUS_COEFF = 0.05;

    Body() : mass_(0), position_(), velocity_(), acceleration_(), id_(next_id_++) {}
    Body(double mass, Vector3 pos, Vector3 vel)
        : mass_(mass), position_(pos), velocity_(vel), acceleration_(), id_(next_id_++) {}

    // Accessors
    double mass() const { return mass_; }
    double radius() const { return compute_radius(mass_); }
    const Vector3& position() const { return position_; }
    const Vector3& velocity() const { return velocity_; }
    const Vector3& acceleration() const { return acceleration_; }
    int id() const { return id_; }

    // Mutators
    void set_mass(double m) { mass_ = m; }
    void set_position(const Vector3& p) { position_ = p; }
    void set_velocity(const Vector3& v) { velocity_ = v; }
    void set_acceleration(const Vector3& a) { acceleration_ = a; }

    /// Compute radius from mass using R = k * M^0.57
    static double compute_radius(double mass) {
        return RADIUS_COEFF * std::pow(mass, 0.57);
    }

    /// Gravitational binding energy: E_bind = 3/5 * G * M^2 / R
    /// In our unit system G = 4π²
    double binding_energy() const;

    /// Kinetic energy: 0.5 * M * v²
    double kinetic_energy() const;

    friend std::ostream& operator<<(std::ostream& os, const Body& b) {
        os << "Body#" << b.id_ << " m=" << b.mass_ << " r=" << b.radius()
           << " pos=" << b.position_ << " vel=" << b.velocity_;
        return os;
    }

private:
    double mass_;
    Vector3 position_;
    Vector3 velocity_;
    Vector3 acceleration_;
    int id_;

    static int next_id_;
};

} // namespace anybody
