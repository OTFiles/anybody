#include <anybody/simulation.hpp>
#include <anybody/render/scene_config.hpp>
#include <anybody/render/camera.hpp>
#include <anybody/render/body_tracker.hpp>
#include <anybody/render/pixel_renderer.hpp>
#include <anybody/render/video_encoder.hpp>

#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: anybody_render <script.yaml>\n";
        return 1;
    }

    std::string script_path = argv[1];

    // 1. Parse scene configuration
    anybody::SceneConfig config;
    try {
        config = anybody::SceneConfig::from_yaml(script_path);
    } catch (const std::exception& e) {
        std::cerr << "Error parsing script: " << e.what() << "\n";
        return 1;
    }

    std::cerr << "Scene loaded: " << config.bodies.size() << " bodies, "
              << config.duration << " yr, " << config.width << "x" << config.height
              << " @" << config.fps << "fps\n";
    std::cerr << "Output: " << config.output_file << "\n";

    // 2. Create simulation and add bodies
    anybody::Simulation sim;
    for (const auto& bd : config.bodies) {
        sim.add_body(anybody::Body(bd.mass, bd.position, bd.velocity));
    }

    // 3. Create body tracker
    anybody::BodyTracker tracker;
    std::vector<std::string> body_names;
    for (const auto& bd : config.bodies) {
        body_names.push_back(bd.name);
    }
    tracker.init(body_names, sim.bodies());

    // Set custom fragment names
    for (const auto& [parent, frags] : config.fragment_names) {
        tracker.set_fragment_names(parent, frags);
    }

    // 4. Create camera
    anybody::Camera camera;
    camera.fov = config.fov;
    camera.set_interpolation(config.interpolation);
    for (const auto& kf : config.keyframes) {
        camera.add_keyframe(kf);
    }

    // 5. Create renderer and encoder
    anybody::PixelRenderer renderer(config.width, config.height);
    anybody::VideoEncoder encoder;

    if (!encoder.open(config.output_file, config.width, config.height,
                       config.fps, config.codec, config.bitrate)) {
        std::cerr << "Failed to open video encoder\n";
        return 1;
    }

    // 6. Render loop
    int total_frames = static_cast<int>(config.duration * config.fps);
    double sim_time = 0.0;

    // Body resolver function for camera
    auto resolve_body = [&](const std::string& name) -> anybody::Vector3 {
        try {
            return tracker.get_position(name, sim.bodies());
        } catch (const std::exception& e) {
            std::cerr << "\nCamera error: " << e.what() << "\n";
            throw;
        }
    };

    for (int frame = 0; frame < total_frames; ++frame) {
        double target_time = static_cast<double>(frame) / config.fps;

        // Advance simulation to target time
        while (sim_time < target_time) {
            for (int s = 0; s < config.substeps; ++s) {
                sim.step(config.dt);
            }
            sim_time = sim.time();
        }

        // Update body tracker (detect collisions)
        tracker.update(sim.bodies());

        // Evaluate camera
        anybody::Vector3 cam_pos, cam_look_at;
        try {
            camera.evaluate(target_time, resolve_body, cam_pos, cam_look_at);
        } catch (const std::exception& e) {
            std::cerr << "\nAborting: " << e.what() << "\n";
            encoder.close();
            return 1;
        }

        // Compute view basis
        anybody::Vector3 cam_fwd, cam_right, cam_up;
        anybody::Camera::compute_view_basis(cam_pos, cam_look_at, cam_fwd, cam_right, cam_up);

        // Render frame
        renderer.render(sim.bodies(), cam_pos, cam_fwd, cam_up, cam_right, camera.fov, sim_time);

        // Encode frame
        if (!encoder.write_frame(renderer.frame_data())) {
            std::cerr << "\nFailed to encode frame " << frame << "\n";
            encoder.close();
            return 1;
        }

        // Progress
        int pct = (frame + 1) * 100 / total_frames;
        std::cerr << "\rRendering: " << std::setw(3) << pct << "% "
                  << "frame " << (frame + 1) << "/" << total_frames
                  << " t=" << std::fixed << std::setprecision(3) << target_time << "yr"
                  << " bodies=" << sim.bodies().size()
                  << std::flush;
    }

    encoder.close();
    std::cerr << "\nDone! Written to " << config.output_file << "\n";

    return 0;
}
