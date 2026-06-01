# CLAUDE.md — Biro Motor Simulator

## Project Overview

Interactive BLDC/PMSM motor simulator with real-time visualization. Simulates three-phase motor control algorithms (FOC, six-step commutation) with precise hardware modeling (PWM, gate drivers, dead time). Built with C++17, CMake, SDL2, ImGui/ImPlot.

## Build Commands

```bash
# Configure (from project root)
cmake -B build -G "MinGW Makefiles"   # Windows with MinGW
cmake -B build                         # Linux / MSVC

# Build
cmake --build build

# Run
./build/simulator.exe                  # Main simulator
./build/single_phase_model.exe         # Single-phase experiment

# Run tests
cmake --build build --target test      # Or: cd build && ctest
```

## Code Style

- **Formatter**: clang-format (LLVM base, 4-space indent, left-aligned pointers) — see `.clang-format`
- **Language**: C++17, no compiler extensions
- **Naming**: `snake_case` for functions, variables, files; `PascalCase` for structs/classes/types
- **Namespace**: `biro` (used in simulator sources)
- **Scalar type**: `config/scalar.h` defines `using Scalar = double;` — use this everywhere instead of raw `double`

## Architecture

```
simulator/        Application layer — main loop (simulator.cpp), motor physics (motor.cpp), GUI (gui.cpp)
controls/         Motor control algorithms — FOC, six-step, PI controller, space vector modulation
board/            Hardware board model — PWM timer, gate driver, dead time (all header-only)
util/             Math utilities — Clarke/Park transforms, sine series, rolling buffer (mostly header-only)
config/           Global config — Scalar typedef (header-only)
wrappers/         SDL2/ImGui RAII wrappers — window, OpenGL context, backend init
global_debug/     Debug logging utility
experiments/      Standalone experiments (single_phase_model)
third_party/      Vendored deps: Eigen, SDL2, ImGui, ImPlot, GLAD
```

### Key Files

| File | Role |
|------|------|
| `simulator/simulator.cpp` | Entry point, main simulation loop |
| `simulator/sim_state.h` | Top-level `SimState` struct (board + motor + FOC + timing) |
| `simulator/motor.cpp` | Motor electrical/kinematic physics stepping |
| `simulator/motor_state.h` | `MotorParams`, `MotorElectricalState`, `MotorKinematicState` |
| `simulator/gui.cpp` | ImGui/ImPlot GUI — plots, controls, parameter tuning |
| `controls/foc.cpp` | Field-Oriented Control current controller |
| `controls/pi_control.cpp` | Generic PI controller with anti-windup |
| `controls/six_step.cpp` | Six-step (trapezoidal) commutation |
| `controls/space_vector_modulation.cpp` | SVPWM — voltage vector to duty cycles |
| `board/gate_state.h` | Gate driver with dead time + diode modeling |
| `board/pwm_state.h` | Triangle-wave PWM timer |
| `util/clarke_transform.cpp` | Power-invariant Clarke (3-phase → αβ) transform |
| `util/rotation.h` | Park transform via complex rotation |

### Data Flow (Closed Loop)

```
Control algorithm → gate commands → PWM timer → gate driver (dead time)
  → pole voltages → motor physics (di/dt, τ = Jα) → state feedback → control algorithm
```

### Three Commutation Modes (switchable at runtime)

1. **Manual** — GUI directly controls gate states
2. **Six-step** — trapezoidal commutation by electrical angle sector
3. **FOC** — Park transform → dual PI controllers (q/d axes) → inverse Park → SVPWM

## Dependencies

All vendored in `third_party/` — no external package installation needed:
- **Eigen** — linear algebra (matrices, vectors)
- **SDL2** — windowing, OpenGL context, input (prebuilt .lib/.dll on Windows)
- **Dear ImGui** — immediate-mode GUI
- **ImPlot** — real-time plotting for ImGui
- **GLAD** — OpenGL function loader
- **Google Test** 1.10.0 — fetched via CMake FetchContent for tests only

## Testing

Tests use Google Test. Source files follow the `*_test.cpp` naming convention:

- `controls/pi_control_test.cpp`
- `controls/space_vector_modulation_test.cpp`
- `util/clarke_transform_test.cpp`
- `util/quantization_test.cpp`
- `util/sine_series_test.cpp`

Disable tests with `cmake -B build -DBIRO_BUILD_TESTS=OFF`.

## CMake Library Structure

Each module is a separate CMake target. Most `util/` and `board/` modules are `INTERFACE` (header-only). `controls/` and `simulator/` modules are `STATIC` libraries. Link dependencies are explicit — check `CMakeLists.txt` when adding cross-module includes.

## Development Notes

- The `examples/` directory contains standalone programs for third-party libraries and is **not** part of the main build targets.
- `simulator/gui.cpp` is the largest single file — it handles all visualization, plotting, and interactive parameter controls.
- Motor back-EMF is modeled as a 5-coefficient odd sine Fourier series; cogging torque uses a 3600-point lookup table.
- PWM supports configurable quantization resolution (1-bit through 16-bit or infinite) to model real timer hardware.
- The simulation timestep defaults to 1 µs; `step_multiplier` controls how many sub-steps run per rendered frame.
