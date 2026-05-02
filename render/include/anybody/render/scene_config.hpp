#pragma once

#include <anybody/render/camera.hpp>
#include <anybody/body.hpp>
#include <map>
#include <string>
#include <vector>

namespace anybody {

/// Parsed scene configuration from a YAML script.
struct SceneConfig {
    // Output settings
    std::string output_file = "output.mp4";
    int width = 1920;
    int height = 1080;
    int fps = 30;
    std::string codec = "libx264";
    std::string bitrate = "5M";

    // Simulation settings
    double dt = 0.001;
    int substeps = 5;
    double duration = 10.0;

    // Body initial conditions
    struct BodyDef {
        std::string name;
        double mass;
        Vector3 position;
        Vector3 velocity;
    };
    std::vector<BodyDef> bodies;

    // Custom fragment names (body_name → list of fragment names)
    std::map<std::string, std::vector<std::string>> fragment_names;

    // Camera settings
    double fov = 60.0;
    Camera::Interpolation interpolation = Camera::Interpolation::Smoothstep;
    std::vector<CameraKeyframe> keyframes;

    // Lock definitions (expanded into keyframes during parsing)
    struct LockDef {
        std::string target;     ///< Body name to track
        double start;           ///< Start time
        double end;             ///< End time
        Vector3 offset{0,0,0};  ///< Camera position offset from target
    };
    std::vector<LockDef> locks;

    /// Parse a YAML file into a SceneConfig.
    /// Throws std::runtime_error on parse errors.
    static SceneConfig from_yaml(const std::string& filepath);
};

} // namespace anybody
