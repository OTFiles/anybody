#include <anybody/render/scene_config.hpp>
#include <yaml-cpp/yaml.h>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace anybody {

static Vector3 parse_vec3(const YAML::Node& node) {
    if (node.IsSequence() && node.size() == 3) {
        return {node[0].as<double>(), node[1].as<double>(), node[2].as<double>()};
    }
    throw std::runtime_error("Expected a 3-element sequence for vector");
}

static PositionSpec parse_position_spec(const YAML::Node& node) {
    if (node.IsSequence()) {
        return PositionSpec::absolute(parse_vec3(node));
    }
    if (node.IsMap()) {
        std::string ref = node["ref"].as<std::string>();
        Vector3 offset{0, 0, 0};
        if (node["offset"]) {
            offset = parse_vec3(node["offset"]);
        }
        return PositionSpec::body_ref(ref, offset);
    }
    throw std::runtime_error("Position must be a [x,y,z] sequence or {ref: name, offset: [x,y,z]}");
}

SceneConfig SceneConfig::from_yaml(const std::string& filepath) {
    SceneConfig config;

    YAML::Node doc;
    try {
        doc = YAML::LoadFile(filepath);
    } catch (const YAML::Exception& e) {
        throw std::runtime_error("Failed to parse YAML file '" + filepath + "': " + e.what());
    }

    // Output section
    if (doc["output"]) {
        auto out = doc["output"];
        if (out["file"]) config.output_file = out["file"].as<std::string>();
        if (out["width"]) config.width = out["width"].as<int>();
        if (out["height"]) config.height = out["height"].as<int>();
        if (out["fps"]) config.fps = out["fps"].as<int>();
        if (out["codec"]) config.codec = out["codec"].as<std::string>();
        if (out["bitrate"]) config.bitrate = out["bitrate"].as<std::string>();
    }

    // Simulation section
    if (doc["simulation"]) {
        auto sim = doc["simulation"];
        if (sim["dt"]) config.dt = sim["dt"].as<double>();
        if (sim["substeps"]) config.substeps = sim["substeps"].as<int>();
        if (sim["duration"]) config.duration = sim["duration"].as<double>();
    }

    // Bodies section
    if (doc["bodies"]) {
        for (const auto& b : doc["bodies"]) {
            BodyDef def;
            def.name = b["name"] ? b["name"].as<std::string>() : "";
            def.mass = b["mass"].as<double>();
            def.position = parse_vec3(b["position"]);
            def.velocity = b["velocity"] ? parse_vec3(b["velocity"]) : Vector3{0, 0, 0};
            config.bodies.push_back(def);
        }
    }

    // Fragment names section
    if (doc["fragment_names"]) {
        for (const auto& entry : doc["fragment_names"]) {
            std::string parent_name = entry.first.as<std::string>();
            std::vector<std::string> names;
            for (const auto& n : entry.second) {
                names.push_back(n.as<std::string>());
            }
            config.fragment_names[parent_name] = names;
        }
    }

    // Camera section
    if (doc["camera"]) {
        auto cam = doc["camera"];
        if (cam["fov"]) config.fov = cam["fov"].as<double>();
        if (cam["interpolation"]) {
            std::string interp = cam["interpolation"].as<std::string>();
            config.interpolation = (interp == "linear")
                ? Camera::Interpolation::Linear
                : Camera::Interpolation::Smoothstep;
        }
        if (cam["keyframes"]) {
            for (const auto& kf : cam["keyframes"]) {
                CameraKeyframe ckf;
                ckf.time = kf["time"].as<double>();
                ckf.position = parse_position_spec(kf["position"]);
                ckf.look_at = parse_position_spec(kf["look_at"]);
                config.keyframes.push_back(ckf);
            }
        }
        // Parse lock definitions and expand into keyframes
        if (cam["lock"]) {
            for (const auto& lk : cam["lock"]) {
                LockDef def;
                def.target = lk["target"].as<std::string>();
                def.start = lk["start"].as<double>();
                def.end = lk["end"].as<double>();
                if (lk["offset"]) {
                    def.offset = parse_vec3(lk["offset"]);
                }
                config.locks.push_back(def);

                // Expand lock into two keyframes (start and end)
                CameraKeyframe kf_start;
                kf_start.time = def.start;
                kf_start.position = PositionSpec::body_ref(def.target, def.offset);
                kf_start.look_at = PositionSpec::body_ref(def.target);
                config.keyframes.push_back(kf_start);

                CameraKeyframe kf_end;
                kf_end.time = def.end;
                kf_end.position = PositionSpec::body_ref(def.target, def.offset);
                kf_end.look_at = PositionSpec::body_ref(def.target);
                config.keyframes.push_back(kf_end);
            }
        }
    }

    return config;
}

} // namespace anybody
