#include <anybody/body.hpp>

namespace anybody {

// Gravitational constant in AU³ / (M☉ · yr²)
static constexpr double G = 4.0 * M_PI * M_PI;

int Body::next_id_ = 0;

double Body::binding_energy() const {
    double r = radius();
    if (r == 0) return 0;
    return 0.6 * G * mass_ * mass_ / r;
}

double Body::kinetic_energy() const {
    return 0.5 * mass_ * velocity_.length_sq();
}

} // namespace anybody
