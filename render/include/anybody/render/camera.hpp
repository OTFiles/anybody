#pragma once

#include <anybody/vector3.hpp>
#include <anybody/body.hpp>
#include <string>
#include <variant>
#include <vector>
#include <algorithm>

namespace anybody {

/// A position specification that can be either an absolute coordinate
/// or a reference to a body with an optional offset.
struct PositionSpec {
    struct Absolute { Vector3 pos; };
    struct BodyRef {
        std::string name;          ///< Body name to track
        Vector3 offset{0, 0, 0};  ///< Offset from body position
    };

    std::variant<Absolute, BodyRef> data;

    static PositionSpec absolute(const Vector3& pos) {
        PositionSpec s; s.data = Absolute{pos}; return s;
    }

    static PositionSpec body_ref(const std::string& name, const Vector3& offset = {0,0,0}) {
        PositionSpec s; s.data = BodyRef{name, offset}; return s;
    }

    bool is_absolute() const { return std::holds_alternative<Absolute>(data); }
    bool is_body_ref() const { return std::holds_alternative<BodyRef>(data); }

    const Absolute& as_absolute() const { return std::get<Absolute>(data); }
    const BodyRef& as_body_ref() const { return std::get<BodyRef>(data); }
};

/// A single camera keyframe
struct CameraKeyframe {
    double time;
    PositionSpec position;
    PositionSpec look_at;
};

/// Camera with keyframe-based animation.
/// Supports linear and smoothstep interpolation.
class Camera {
public:
    enum class Interpolation { Linear, Smoothstep };

    double fov = 60.0;

    void set_interpolation(Interpolation interp) { interp_ = interp; }
    void add_keyframe(const CameraKeyframe& kf);

    static void compute_view_basis(const Vector3& pos, const Vector3& look_at,
                                    Vector3& forward, Vector3& right, Vector3& up);

    /// Resolve a PositionSpec to a world-space Vector3.
    template<typename Tracker>
    Vector3 resolve_spec(const PositionSpec& spec, const Tracker& resolve_body) const {
        if (spec.is_absolute()) {
            return spec.as_absolute().pos;
        }
        auto& ref = spec.as_body_ref();
        return resolve_body(ref.name) + ref.offset;
    }

    /// Evaluate camera position and look_at at simulation time t.
    template<typename Tracker>
    void evaluate(double t, const Tracker& resolve_body,
                  Vector3& out_pos, Vector3& out_look_at) const {
        if (keyframes_.empty()) {
            out_pos = {0, 0, -30};
            out_look_at = {0, 0, 0};
            return;
        }

        if (keyframes_.size() == 1 || t <= keyframes_.front().time) {
            out_pos = resolve_spec(keyframes_.front().position, resolve_body);
            out_look_at = resolve_spec(keyframes_.front().look_at, resolve_body);
            return;
        }

        if (t >= keyframes_.back().time) {
            out_pos = resolve_spec(keyframes_.back().position, resolve_body);
            out_look_at = resolve_spec(keyframes_.back().look_at, resolve_body);
            return;
        }

        size_t idx = 0;
        for (size_t i = 0; i + 1 < keyframes_.size(); ++i) {
            if (t >= keyframes_[i].time && t < keyframes_[i + 1].time) {
                idx = i;
                break;
            }
        }

        const auto& kf0 = keyframes_[idx];
        const auto& kf1 = keyframes_[idx + 1];
        double alpha = (t - kf0.time) / (kf1.time - kf0.time);
        alpha = std::clamp(alpha, 0.0, 1.0);
        double s = (interp_ == Interpolation::Smoothstep) ? do_smoothstep(alpha) : alpha;

        Vector3 pos0 = resolve_spec(kf0.position, resolve_body);
        Vector3 pos1 = resolve_spec(kf1.position, resolve_body);
        Vector3 look0 = resolve_spec(kf0.look_at, resolve_body);
        Vector3 look1 = resolve_spec(kf1.look_at, resolve_body);

        out_pos = pos0 + (pos1 - pos0) * s;
        out_look_at = look0 + (look1 - look0) * s;
    }

private:
    std::vector<CameraKeyframe> keyframes_;
    Interpolation interp_ = Interpolation::Smoothstep;

    static double do_smoothstep(double t) {
        t = std::clamp(t, 0.0, 1.0);
        return t * t * (3.0 - 2.0 * t);
    }
};

} // namespace anybody
