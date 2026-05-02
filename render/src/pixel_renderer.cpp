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

    // Surface parameters (temperature-dependent)
    StarSurface::Params params = StarSurface::params_from_mass(body.mass());

    // Smooth detail blend based on apparent size (no hard threshold)
    double detail = StarSurface::detail_blend(pixel_r);

    // Compute corona extent: how many pixels beyond the disk to render corona
    // Corona extends to ~3 radii from center
    int corona_pixel_r = pixel_r * 3;

    // Total rendering extent: corona + glow
    int render_r = corona_pixel_r + std::max(4, pixel_r / 4);

    for (int dy = -render_r; dy <= render_r; ++dy) {
        for (int dx = -render_r; dx <= render_r; ++dx) {
            double r2 = static_cast<double>(dx * dx + dy * dy) / (pixel_r * pixel_r);
            if (r2 > static_cast<double>(render_r * render_r) / (pixel_r * pixel_r)) continue;

            int px = screen_x + dx;
            int py = screen_y + dy;

            double r = std::sqrt(r2); // Distance from center in radii

            if (r <= 1.0) {
                // === STELLAR DISK ===
                double cos_theta = std::sqrt(std::max(0.0, 1.0 - r2));

                double mod_r = 1.0, mod_g = 1.0, mod_b = 1.0;

                if (detail > 0.0 && pixel_r > 3) {
                    // Full surface computation
                    double phi = std::atan2(static_cast<double>(dy), static_cast<double>(dx));

                    double surf_r, surf_g, surf_b;
                    StarSurface::compute(cos_theta, phi, time, body.id(), params,
                                         surf_r, surf_g, surf_b);

                    // Blend between simple limb darkening and full surface
                    double simple_ld = StarSurface::limb_darkening(cos_theta, params.limb_u);
                    mod_r = simple_ld + detail * (surf_r - simple_ld);
                    mod_g = simple_ld + detail * (surf_g - simple_ld);
                    mod_b = simple_ld + detail * (surf_b - simple_ld);
                } else {
                    // Simple limb darkening for distant/small stars
                    double ld = StarSurface::limb_darkening(cos_theta, params.limb_u);
                    mod_r = ld;
                    mod_g = ld;
                    mod_b = ld;
                }

                int cr = static_cast<int>(color.r * mod_r);
                int cg = static_cast<int>(color.g * mod_g);
                int cb = static_cast<int>(color.b * mod_b);

                set_pixel(px, py, static_cast<float>(sz),
                          static_cast<uint8_t>(std::clamp(cr, 0, 255)),
                          static_cast<uint8_t>(std::clamp(cg, 0, 255)),
                          static_cast<uint8_t>(std::clamp(cb, 0, 255)),
                          255);

            } else {
                // === CORONA + GLOW (outside the disk) ===
                double corona_r, corona_g, corona_b;
                StarSurface::compute_corona(r, std::atan2(static_cast<double>(dy), static_cast<double>(dx)),
                                            time, body.id(), params,
                                            corona_r, corona_g, corona_b);

                // Additional soft glow layer (scattered light halo)
                double glow = std::exp(-(r - 1.0) * 2.0) * 0.4;

                // Combine corona and glow
                double total_r = corona_r + glow;
                double total_g = corona_g + glow * 0.9;
                double total_b = corona_b + glow * 0.7;

                // Skip if too dim
                if (total_r < 0.005 && total_g < 0.005 && total_b < 0.005) continue;

                // Compute alpha: fade out at corona edge
                double fade_start = 2.5; // Start fading at 2.5 radii
                double alpha = 255.0;
                if (r > fade_start) {
                    alpha = 255.0 * std::max(0.0, 1.0 - (r - fade_start) / (3.0 - fade_start));
                }

                add_pixel(px, py,
                          static_cast<uint8_t>(std::clamp(static_cast<int>(color.r * total_r), 0, 255)),
                          static_cast<uint8_t>(std::clamp(static_cast<int>(color.g * total_g), 0, 255)),
                          static_cast<uint8_t>(std::clamp(static_cast<int>(color.b * total_b), 0, 255)),
                          static_cast<uint8_t>(static_cast<int>(alpha)));
            }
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
