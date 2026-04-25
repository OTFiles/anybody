#include <anybody/simulation.hpp>

#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <termios.h>
#include <time.h>
#include <unistd.h>
#include <vector>

// ── Terminal helpers ────────────────────────────────────────────────

void enable_raw_mode(termios& orig) {
    tcgetattr(STDIN_FILENO, &orig);
    termios raw = orig;
    raw.c_lflag &= ~(ECHO | ICANON);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 1; // 100ms timeout for read
    tcsetattr(STDIN_FILENO, TCSANOW, &raw);
}

void disable_raw_mode(const termios& orig) {
    tcsetattr(STDIN_FILENO, TCSANOW, &orig);
}

bool kbhit() {
    char c;
    int n = read(STDIN_FILENO, &c, 1);
    if (n > 0) {
        // Push back — we'll read it again
        ungetc(c, stdin);
        return true;
    }
    return false;
}

int getch() {
    char c;
    int n = read(STDIN_FILENO, &c, 1);
    return (n > 0) ? static_cast<unsigned char>(c) : -1;
}

// ── Camera ──────────────────────────────────────────────────────────

struct Camera {
    anybody::Vector3 pos{0, 0, -30};  // Camera position in world space
    double yaw = 0.0;    // Rotation around Y axis (radians)
    double pitch = 0.0;  // Rotation around X axis (radians)
    double fov = 60.0;   // Field of view in degrees
    double move_speed = 0.5;
    double rotate_speed = 0.05;

    /// Transform a world-space point into camera space
    anybody::Vector3 world_to_camera(const anybody::Vector3& p) const {
        // Translate
        anybody::Vector3 v = p - pos;

        // Rotate around Y (yaw)
        double cy = std::cos(yaw), sy = std::sin(yaw);
        double x1 = v.x * cy + v.z * sy;
        double y1 = v.y;
        double z1 = -v.x * sy + v.z * cy;

        // Rotate around X (pitch)
        double cp = std::cos(pitch), sp = std::sin(pitch);
        double x2 = x1;
        double y2 = y1 * cp - z1 * sp;
        double z2 = y1 * sp + z1 * cp;

        return {x2, y2, z2};
    }
};

// ── ASCII Renderer ──────────────────────────────────────────────────

class AsciiRenderer {
public:
    AsciiRenderer(int width, int height) : width_(width), height_(height) {}

    /// Render bodies to a string buffer using perspective projection
    std::string render(const std::vector<anybody::Body>& bodies, const Camera& cam) {
        // Clear buffer
        buffer_.assign(width_ * height_, ' ');

        // Depth buffer for occlusion (stores z in camera space)
        depth_.assign(width_ * height_, 1e18);

        for (const auto& body : bodies) {
            draw_body(body, cam);
        }

        // Build output string
        std::ostringstream oss;
        oss << "\033[H"; // Move cursor to top-left

        for (int y = 0; y < height_; ++y) {
            for (int x = 0; x < width_; ++x) {
                char c = buffer_[y * width_ + x];
                oss << c;
            }
            oss << '\n';
        }

        return oss.str();
    }

private:
    int width_;
    int height_;
    std::vector<char> buffer_;
    std::vector<double> depth_;

    // Brightness characters from dim to bright
    static constexpr const char* SHADES = " .,:;+*#%@";

    void draw_body(const anybody::Body& body, const Camera& cam) {
        anybody::Vector3 cam_pos = cam.world_to_camera(body.position());

        // Body must be in front of camera
        if (cam_pos.z <= 0.1) return;

        // Perspective projection
        double aspect = static_cast<double>(width_) / height_;
        double fov_rad = cam.fov * M_PI / 180.0;
        double scale = 1.0 / std::tan(fov_rad / 2.0);

        double sx = (cam_pos.x * scale / aspect) / cam_pos.z;
        double sy = (cam_pos.y * scale) / cam_pos.z;

        // Screen coordinates
        int screen_x = static_cast<int>(width_ / 2.0 + sx * width_ / 2.0);
        int screen_y = static_cast<int>(height_ / 2.0 - sy * height_ / 2.0);

        // Apparent radius in screen space
        double apparent_r = (body.radius() * scale / aspect) / cam_pos.z;
        int pixel_r = std::max(1, static_cast<int>(apparent_r * width_ / 2.0));

        // Brightness based on distance
        double dist = cam_pos.length();
        int shade_idx = std::min(9, std::max(0,
            static_cast<int>(10.0 / (1.0 + dist * 0.15))));
        char shade = SHADES[shade_idx];

        // Draw filled circle
        for (int dy = -pixel_r; dy <= pixel_r; ++dy) {
            for (int dx = -pixel_r; dx <= pixel_r; ++dx) {
                if (dx * dx + dy * dy > pixel_r * pixel_r) continue;

                int px = screen_x + dx;
                int py = screen_y + dy;
                if (px < 0 || px >= width_ || py < 0 || py >= height_) continue;

                int idx = py * width_ + px;
                // Depth test
                if (cam_pos.z < depth_[idx]) {
                    depth_[idx] = cam_pos.z;
                    // Brighter at center
                    int local_shade = std::min(9, shade_idx + (pixel_r > 2 ? 1 : 0));
                    if (dx * dx + dy * dy < (pixel_r * pixel_r) / 4) {
                        local_shade = std::min(9, local_shade + 1);
                    }
                    buffer_[idx] = SHADES[local_shade];
                }
            }
        }
    }
};

// ── Demo ────────────────────────────────────────────────────────────

int main() {
    // Terminal size
    // Default values; try to detect actual size
    int term_w = 80, term_h = 24;
#ifdef TIOCGSIZE
    struct tsize ts;
    if (ioctl(STDIN_FILENO, TIOCGSIZE, &ts) == 0) {
        term_w = ts.ts_cols;
        term_h = ts.ts_rows;
    }
#elif defined(TIOCGWINSZ)
    struct winsize ws;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0) {
        term_w = ws.ws_col;
        term_h = ws.ws_row;
    }
#endif

    int render_w = term_w;
    int render_h = term_h - 3; // Leave room for HUD

    termios orig_term;
    enable_raw_mode(orig_term);
    std::cout << "\033[2J\033[H"; // Clear screen
    std::cout << "\033[?25l";     // Hide cursor

    // Create simulation with 3 random stars
    anybody::Simulation sim;
    srand(static_cast<unsigned>(time(nullptr)));

    auto rand_pos = []() {
        return anybody::Vector3(
            (rand() % 2000 - 1000) / 100.0,
            (rand() % 2000 - 1000) / 100.0,
            (rand() % 2000 - 1000) / 100.0
        );
    };

    // Three stars with different masses to make things interesting
    sim.add_body(anybody::Body(1.0 + (rand() % 100) / 50.0, rand_pos(),
        anybody::Vector3((rand() % 100 - 50) / 200.0,
                         (rand() % 100 - 50) / 200.0,
                         (rand() % 100 - 50) / 200.0)));
    sim.add_body(anybody::Body(0.5 + (rand() % 100) / 100.0, rand_pos(),
        anybody::Vector3((rand() % 100 - 50) / 200.0,
                         (rand() % 100 - 50) / 200.0,
                         (rand() % 100 - 50) / 200.0)));
    sim.add_body(anybody::Body(2.0 + (rand() % 100) / 50.0, rand_pos(),
        anybody::Vector3((rand() % 100 - 50) / 200.0,
                         (rand() % 100 - 50) / 200.0,
                         (rand() % 100 - 50) / 200.0)));

    // Track collision events
    int collision_count = 0;
    sim.on_collision([&](const std::vector<anybody::Body>&, const std::pair<size_t,size_t>&) {
        collision_count++;
    });

    Camera cam;
    AsciiRenderer renderer(render_w, render_h);

    double dt = 0.001; // 0.001 years per step (~8.76 hours)
    bool running = true;
    bool paused = false;

    auto handle_input = [&]() {
        int ch = getch();
        if (ch < 0) return;

        // Handle escape sequences for arrow keys
        if (ch == 27) {
            // ESC sequence: ESC [ A/B/C/D
            int ch2 = getch();
            if (ch2 == '[') {
                int ch3 = getch();
                switch (ch3) {
                    case 'A': cam.pitch += cam.rotate_speed; break;  // Up
                    case 'B': cam.pitch -= cam.rotate_speed; break;  // Down
                    case 'C': cam.yaw += cam.rotate_speed; break;    // Right
                    case 'D': cam.yaw -= cam.rotate_speed; break;    // Left
                }
            }
            return;
        }

        switch (ch) {
            // Movement: WASD + QE (up/down)
            case 'w': case 'W': {
                double cy = std::cos(cam.yaw), sy = std::sin(cam.yaw);
                cam.pos.x += cy * cam.move_speed;
                cam.pos.z -= sy * cam.move_speed;
                break;
            }
            case 's': case 'S': {
                double cy = std::cos(cam.yaw), sy = std::sin(cam.yaw);
                cam.pos.x -= cy * cam.move_speed;
                cam.pos.z += sy * cam.move_speed;
                break;
            }
            case 'a': case 'A': {
                double cy = std::cos(cam.yaw), sy = std::sin(cam.yaw);
                cam.pos.x -= sy * cam.move_speed;
                cam.pos.z -= cy * cam.move_speed;
                break;
            }
            case 'd': case 'D': {
                double cy = std::cos(cam.yaw), sy = std::sin(cam.yaw);
                cam.pos.x += sy * cam.move_speed;
                cam.pos.z += cy * cam.move_speed;
                break;
            }
            case 'q': case 'Q':
                cam.pos.y += cam.move_speed; break;
            case 'e': case 'E':
                cam.pos.y -= cam.move_speed; break;
            // Rotation: arrow keys already handled above; also JKLI
            case 'j': case 'J': cam.yaw -= cam.rotate_speed; break;
            case 'l': case 'L': cam.yaw += cam.rotate_speed; break;
            case 'i': case 'I': cam.pitch += cam.rotate_speed; break;
            case 'k': case 'K': cam.pitch -= cam.rotate_speed; break;
            // Speed control
            case '+': case '=': dt *= 1.5; break;
            case '-': case '_': dt /= 1.5; break;
            // Pause
            case ' ': paused = !paused; break;
            // Quit
            case 'x': case 'X': case 3: running = false; break; // Ctrl-C or X
        }
    };

    while (running) {
        handle_input();

        if (!paused) {
            // Multiple sub-steps for stability
            for (int i = 0; i < 5; ++i) {
                sim.step(dt);
            }
        }

        // Render
        std::string frame = renderer.render(sim.bodies(), cam);

        // HUD
        std::ostringstream hud;
        hud << "anybody demo | t=" << std::fixed << std::setprecision(3) << sim.time()
            << "yr | bodies=" << sim.bodies().size()
            << " | collisions=" << collision_count
            << " | dt=" << dt
            << (paused ? " | PAUSED" : "")
            << " | WASD+QE move | Arrows/IJKL rotate | Space pause | +/- speed | X quit\n";

        // Body info
        for (const auto& b : sim.bodies()) {
            hud << "  #" << b.id() << " m=" << std::fixed << std::setprecision(2) << b.mass()
                << " r=" << std::setprecision(4) << b.radius()
                << " pos=" << b.position() << "\n";
        }

        std::cout << frame << hud.str() << std::flush;

        // Frame delay (~30 FPS)
        usleep(33000);
    }

    // Cleanup
    std::cout << "\033[?25h"; // Show cursor
    disable_raw_mode(orig_term);
    std::cout << "\033[2J\033[HGoodbye!\n";

    return 0;
}
