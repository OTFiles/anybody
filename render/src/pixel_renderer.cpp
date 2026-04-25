#include <anybody/render/pixel_renderer.hpp>
#include <algorithm>
#include <cmath>

namespace anybody {

PixelRenderer::PixelRenderer(int width, int height)
    : width_(width), height_(height),
      frame_(width * height * 4, 0),
      depth_(width * height, 1e18f) {}

PixelRenderer::~PixelRenderer() = default;

void PixelRenderer::clear() {
    std::fill(frame_.begin(), frame_.end(), 0);
    std::fill(depth_.begin(), depth_.end(), 1e18f);
}

Vector3 PixelRenderer::world_to_camera(const Vector3& p,
                                        const Vector3& cam_pos,
                                        const Vector3& cam_fwd,
                                        const Vector3& cam_up,
                                        const Vector3& cam_right) const {
    Vector3 d = p - cam_pos;
    return {
        d.dot(cam_right),
        d.dot(cam_up),
        d.dot(cam_fwd)   // Positive Z = in front of camera
    };
}

bool PixelRenderer::project(const Vector3& cam, double fov,
                             double& sx, double& sy, double& sz) const {
    if (cam.z <= 0.01) return false;
    sz = cam.z;

    double aspect = static_cast<double>(width_) / height_;
    double fov_rad = fov * M_PI / 180.0;
    double scale = 1.0 / std::tan(fov_rad / 2.0);

    sx = (cam.x * scale / aspect) / cam.z;
    sy = (cam.y * scale) / cam.z;
    return true;
}

void PixelRenderer::set_pixel(int x, int y, float z,
                               uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    if (x < 0 || x >= width_ || y < 0 || y >= height_) return;
    int idx = y * width_ + x;
    if (z < depth_[idx]) {
        depth_[idx] = z;
        int bi = idx * 4;
        frame_[bi + 0] = r;
        frame_[bi + 1] = g;
        frame_[bi + 2] = b;
        frame_[bi + 3] = a;
    }
}

void PixelRenderer::add_pixel(int x, int y, uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    if (x < 0 || x >= width_ || y < 0 || y >= height_) return;
    int idx = y * width_ + x;
    int bi = idx * 4;
    // Additive blend
    int rr = frame_[bi + 0] + static_cast<int>(r) * a / 255;
    int gg = frame_[bi + 1] + static_cast<int>(g) * a / 255;
    int bb = frame_[bi + 2] + static_cast<int>(b) * a / 255;
    frame_[bi + 0] = static_cast<uint8_t>(std::min(255, rr));
    frame_[bi + 1] = static_cast<uint8_t>(std::min(255, gg));
    frame_[bi + 2] = static_cast<uint8_t>(std::min(255, bb));
    frame_[bi + 3] = 255;
}

void PixelRenderer::draw_body(const Body& body,
                               const Vector3& cam_pos,
                               const Vector3& cam_fwd,
                               const Vector3& cam_up,
                               const Vector3& cam_right,
                               double fov,
                               double time) {
    Vector3 cam = world_to_camera(body.position(), cam_pos, cam_fwd, cam_up, cam_right);

    double sx, sy, sz;
    if (!project(cam, fov, sx, sy, sz)) return;

    double aspect = static_cast<double>(width_) / height_;
    double fov_rad = fov * M_PI / 180.0;
    double scale = 1.0 / std::tan(fov_rad / 2.0);

    // Apparent radius in screen space (NDC)
    double apparent_r_ndc = (body.radius() * scale / aspect) / cam.z;
    int pixel_r = std::max(1, static_cast<int>(apparent_r_ndc * width_ / 2.0));

    int screen_x = static_cast<int>(width_ / 2.0 + sx * width_ / 2.0);
    int screen_y = static_cast<int>(height_ / 2.0 - sy * height_ / 2.0);

    // Star base color from mass
    StarColor color = StarColor::from_mass(body.mass());

    // Check if close enough for surface detail
    double dist_to_surface = (cam_pos - body.position()).length() - body.radius();
    bool close_up = dist_to_surface < body.radius() * 5.0;

    // Draw the stellar disk
    for (int dy = -pixel_r; dy <= pixel_r; ++dy) {
        for (int dx = -pixel_r; dx <= pixel_r; ++dx) {
            double r2 = static_cast<double>(dx * dx + dy * dy) / (pixel_r * pixel_r);
            if (r2 > 1.0) continue;

            int px = screen_x + dx;
            int py = screen_y + dy;

            double cos_theta = std::sqrt(std::max(0.0, 1.0 - r2)); // cos of angle from normal

            // Surface detail (close-up)
            double brightness = 1.0;
            if (close_up && pixel_r > 5) {
                double theta = std::acos(cos_theta);
                double phi = std::atan2(static_cast<double>(dy), static_cast<double>(dx));
                brightness = StarSurface::compute(theta, phi, time, body.id());
            } else {
                // Simple limb darkening even at distance
                brightness = StarSurface::limb_darkening(cos_theta, 0.6);
            }

            // Apply brightness to color
            int cr = static_cast<int>(color.r * brightness);
            int cg = static_cast<int>(color.g * brightness);
            int cb = static_cast<int>(color.b * brightness);

            set_pixel(px, py, static_cast<float>(sz),
                      static_cast<uint8_t>(std::min(255, cr)),
                      static_cast<uint8_t>(std::min(255, cg)),
                      static_cast<uint8_t>(std::min(255, cb)),
                      255);
        }
    }

    // Glow halo around the star
    int glow_r = pixel_r + std::max(3, pixel_r / 3);
    for (int dy = -glow_r; dy <= glow_r; ++dy) {
        for (int dx = -glow_r; dx <= glow_r; ++dx) {
            double r2 = static_cast<double>(dx * dx + dy * dy) / (pixel_r * pixel_r);
            if (r2 <= 1.0 || r2 > static_cast<double>(glow_r * glow_r) / (pixel_r * pixel_r)) continue;

            int px = screen_x + dx;
            int py = screen_y + dy;

            // Exponential decay outside the disk
            double r = std::sqrt(r2);
            double glow = std::exp(-(r - 1.0) * 3.0) * 0.6;

            add_pixel(px, py,
                      static_cast<uint8_t>(color.r * glow),
                      static_cast<uint8_t>(color.g * glow),
                      static_cast<uint8_t>(color.b * glow),
                      180);
        }
    }
}

void PixelRenderer::render(const std::vector<Body>& bodies,
                            const Vector3& cam_pos,
                            const Vector3& cam_fwd,
                            const Vector3& cam_up,
                            const Vector3& cam_right,
                            double fov,
                            double time) {
    clear();

    // Sort bodies by distance (far to near) for correct occlusion
    std::vector<size_t> indices(bodies.size());
    for (size_t i = 0; i < bodies.size(); ++i) indices[i] = i;
    std::sort(indices.begin(), indices.end(), [&](size_t a, size_t b) {
        double da = (bodies[a].position() - cam_pos).length_sq();
        double db = (bodies[b].position() - cam_pos).length_sq();
        return da > db; // Far first
    });

    for (size_t i : indices) {
        draw_body(bodies[i], cam_pos, cam_fwd, cam_up, cam_right, fov, time);
    }
}

} // namespace anybody
