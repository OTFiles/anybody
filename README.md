# anybody

A lightweight C++17 library for 3D N-body gravitational simulation with stellar collision physics, plus an offline MP4 renderer.

## Features

- Newtonian gravity in astronomical unit system (AU, M☉, yr)
- Velocity Verlet integration (symplectic, good long-term energy conservation)
- Stellar mass-radius relation: `R = k · M^0.57`
- Deterministic collision resolution:
  - **Fusion** when collision kinetic energy < gravitational binding energy
  - **Fragmentation** when collision kinetic energy ≥ gravitational binding energy
  - Momentum and mass conserved in both cases; fragment mass ratio determined by energy partition
- Extensible OOP design — easy to add new force types, collision strategies, or body properties
- No rendering dependency — library is pure physics; bring your own renderer
- **Offline MP4 renderer** with FFmpeg C API: YAML script → pixel-perfect video

## Build

### Dependencies

- CMake ≥ 3.14, C++17 compiler
- FFmpeg development libraries (libavcodec, libavformat, libavutil, libswscale)
- yaml-cpp
- pkg-config

```bash
mkdir build && cd build
cmake ..
cmake --build .
```

This produces:
- `libanybody.a` — the physics library
- `anybody_demo` — interactive CLI demo
- `libanybody_render_lib.a` — the render library
- `anybody_render` — offline MP4 renderer

## Library Architecture

```
include/anybody/
├── vector3.hpp           # 3D vector math (dot, cross, normalize, etc.)
├── body.hpp              # CelestialBody with mass-radius relation
├── physics_engine.hpp    # Gravity computation + Velocity Verlet integrator
├── collision_handler.hpp # Fusion / fragmentation collision resolver
└── simulation.hpp        # Top-level simulation orchestrator
```

### Quick API Usage

```cpp
#include <anybody/simulation.hpp>

anybody::Simulation sim;
sim.add_body(anybody::Body(1.0, {0, 0, 0}, {0, 0.5, 0}));    // 1 M☉
sim.add_body(anybody::Body(0.5, {5, 0, 0}, {0, -0.3, 0.1})); // 0.5 M☉

double dt = 0.001; // years
sim.step(dt);

for (const auto& body : sim.bodies()) {
    std::cout << body << "\n";
}
```

### Extending

| Extension point | How |
|---|---|
| Custom forces | Modify `PhysicsEngine::compute_accelerations()` or subclass |
| Collision strategy | Override `CollisionHandler` static methods |
| Body properties | Subclass `Body` with additional fields |
| Renderer | Read `Simulation::bodies()` and render however you like |

## Physics Details

### Unit System

All computations use astronomical units:

| Quantity | Unit |
|---|---|
| Length | AU |
| Mass | Solar masses (M☉) |
| Time | Years |
| G | 4π² AU³/(M☉·yr²) |

### Mass-Radius Relation

```
R = 0.05 · M^0.57   (AU)
```

The coefficient is scaled up from realistic values for simulation visibility.

### Collision Resolution

1. **Detection**: Two bodies collide when distance < sum of radii
2. **Decision criterion**:
   - Collision kinetic energy (in COM frame): `E_kin = 0.5 · μ · v_rel²`
   - Binding energy of merged body: `E_bind = 3/5 · G · M_total² / R_merged`
   - `E_kin < E_bind` → **fusion** (merge into one body, momentum conserved)
   - `E_kin ≥ E_bind` → **fragmentation** (split into fragments)
3. **Fragmentation details**:
   - Mass ratio `m₁/m₂ = (E_kin/E_bind - 1) + 1`, clamped to [1, 5]
   - Ejection velocities along collision axis from momentum + energy conservation
   - All calculations deterministic — no randomness

## CLI Demo

The demo spawns 3 random stars and renders them via perspective-projected ASCII in the terminal.

### Controls

| Key | Action |
|---|---|
| W/A/S/D | Move forward/left/back/right |
| Q/E | Move up/down |
| Arrow keys or I/J/K/L | Rotate camera |
| Space | Pause / resume |
| + / - | Speed up / slow down time |
| X or Ctrl+C | Quit |

## Offline Renderer (anybody_render)

Renders a simulation to MP4 video based on a YAML script. Features:
- Main-sequence star colors (mass → effective temperature → blackbody RGB)
- Keyframe camera animation with body tracking and offsets
- Limb darkening and glow halos
- **Experimental**: procedural surface textures (simplex noise) when camera is close to a star
- Body name tracking across collisions (fusion/fragmentation)
- Fully configurable output (resolution, fps, codec, bitrate)

### Usage

```bash
./anybody_render script.yaml
```

### YAML Script Format

```yaml
output:
  file: "output.mp4"
  width: 1920
  height: 1080
  fps: 30
  codec: "libx264"       # optional
  bitrate: "5M"          # optional

simulation:
  dt: 0.001
  substeps: 5
  duration: 10.0

bodies:
  - name: "Alpha"
    mass: 2.0
    position: [5.0, 0.0, 0.0]
    velocity: [0.0, 0.3, 0.1]
  - name: "Beta"
    mass: 1.0
    position: [-3.0, 2.0, 0.0]
    velocity: [0.1, -0.2, 0.0]

# Optional: custom fragment names after collision
fragment_names:
  Alpha: ["Alpha-a", "Alpha-b"]

camera:
  fov: 60.0
  interpolation: "smoothstep"  # linear | smoothstep
  keyframes:
    - time: 0.0
      position: [0, 5, -20]       # absolute coordinates
      look_at: [0, 0, 0]
    - time: 3.0
      position: { ref: "Alpha", offset: [0, 2, -5] }  # relative to Alpha
      look_at: { ref: "Alpha" }                         # track Alpha
    - time: 10.0
      position: [0, 3, -25]
      look_at: [0, 0, 0]
```

### Camera Body References

- `position` and `look_at` can be:
  - An absolute coordinate: `[x, y, z]`
  - A body reference with offset: `{ ref: "Name", offset: [dx, dy, dz] }`
- `offset` is optional (defaults to `[0, 0, 0]`)
- Body positions are resolved per-frame, so the camera tracks moving stars
- Referencing a body destroyed by collision **throws an error and stops rendering**

### Collision Name Tracking

| Event | Naming rule |
|---|---|
| Fusion | Merged body inherits the name of the more massive participant |
| Fragmentation | Auto-named `Name-1`, `Name-2` (or use `fragment_names` in script) |

### Star Colors

Mass is mapped to effective temperature via the main-sequence HR diagram, then temperature to RGB using the Tanner Helland blackbody approximation:

| Mass (M☉) | Spectral type | Temperature | Color |
|---|---|---|---|
| < 0.3 | M | ~3000 K | Red-orange |
| 0.3–0.8 | K | ~4000 K | Orange |
| 0.8–1.0 | G | ~5800 K | Yellow-white |
| 1.0–1.5 | F | ~6800 K | White |
| 1.5–3.0 | A/B | ~10000 K | Blue-white |
| > 3.0 | O | ~30000 K | Blue |

### Renderer Architecture

```
render/include/anybody/render/
├── scene_config.hpp    # YAML script parser
├── camera.hpp          # Keyframe camera with body reference tracking
├── star_color.hpp      # Mass → temperature → RGB mapping
├── star_surface.hpp    # Procedural stellar surface textures (experimental)
├── pixel_renderer.hpp  # RGBA framebuffer + depth buffer renderer
├── video_encoder.hpp   # FFmpeg C API wrapper
└── body_tracker.hpp    # Body name tracking across collisions
```

## License

MIT
