# anybody

A lightweight C++17 library for 3D N-body gravitational simulation with stellar collision physics.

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

## Build

```bash
mkdir build && cd build
cmake ..
cmake --build .
```

This produces:
- `libanybody.a` — the static library
- `anybody_demo` — CLI demo executable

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

## License

MIT
