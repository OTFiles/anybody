#include <anybody/render/camera.hpp>
#include <algorithm>
#include <stdexcept>

namespace anybody {

void Camera::add_keyframe(const CameraKeyframe& kf) {
    keyframes_.push_back(kf);
    // Keep sorted by time
    std::sort(keyframes_.begin(), keyframes_.end(),
              [](const CameraKeyframe& a, const CameraKeyframe& b) {
                  return a.time < b.time;
              });
}

void Camera::compute_view_basis(const Vector3& pos, const Vector3& look_at,
                                 Vector3& forward, Vector3& right, Vector3& up) {
    static const Vector3 WORLD_UP{0, 1, 0};
    forward = (look_at - pos).normalized();
    right = forward.cross(WORLD_UP).normalized();
    if (right.length() < 1e-8) {
        // Looking straight up/down
        right = Vector3{1, 0, 0};
    }
    up = right.cross(forward).normalized();
}

// Template implementation — must be in header, but we also need explicit
// instantiation hint. Since it's a template, it's header-only.

} // namespace anybody
