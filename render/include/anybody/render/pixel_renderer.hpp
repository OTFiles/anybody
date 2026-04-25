#pragma once

#include <anybody/body.hpp>
#include <anybody/render/star_color.hpp>
#include <anybody/render/star_surface.hpp>
#include <anybody/vector3.hpp>
#include <cstdint>
#include <vector>

namespace anybody {

/// Pixel-level renderer that produces RGBA frames.
class PixelRenderer {
public:
    PixelRenderer(int width, int height);
    ~PixelRenderer();

    /// Render all bodies from the given camera viewpoint.
    /// \param bodies  Current body list
    /// \param cam_pos Camera world position
    /// \param cam_fwd Camera forward direction
    /// \param cam_up  Camera up direction
    /// \param cam_right Camera right direction
    /// \param fov     Field of view in degrees
    /// \param time    Current simulation time (for surface animation)
    void render(const std::vector<Body>& bodies,
                const Vector3& cam_pos,
                const Vector3& cam_fwd,
                const Vector3& cam_up,
                const Vector3& cam_right,
                double fov,
                double time);

    /// Get the RGBA frame buffer (width * height * 4 bytes)
    uint8_t* frame_data() { return frame_.data(); }
    const uint8_t* frame_data() const { return frame_.data(); }

    int width() const { return width_; }
    int height() const { return height_; }

private:
    int width_;
    int height_;
    std::vector<uint8_t> frame_;   // RGBA
    std::vector<float> depth_;     // Z-buffer

    /// Clear frame to black and depth to infinity
    void clear();

    /// Transform world point to camera space
    Vector3 world_to_camera(const Vector3& p,
                            const Vector3& cam_pos,
                            const Vector3& cam_fwd,
                            const Vector3& cam_up,
                            const Vector3& cam_right) const;

    /// Project camera-space point to screen coordinates
    /// Returns false if point is behind camera
    bool project(const Vector3& cam_pos, double fov,
                 double& sx, double& sy, double& sz) const;

    /// Draw a single body
    void draw_body(const Body& body,
                   const Vector3& cam_pos,
                   const Vector3& cam_fwd,
                   const Vector3& cam_up,
                   const Vector3& cam_right,
                   double fov,
                   double time);

    /// Set a pixel with depth test
    void set_pixel(int x, int y, float z,
                   uint8_t r, uint8_t g, uint8_t b, uint8_t a);

    /// Additive blend a pixel (for glow)
    void add_pixel(int x, int y, uint8_t r, uint8_t g, uint8_t b, uint8_t a);
};

} // namespace anybody
