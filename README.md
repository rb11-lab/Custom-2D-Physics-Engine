# Custom 2D Physics Engine

A C++17 physics engine for experimenting with continuous collision detection, impulse-based collision resolution, and numerical stability in two-dimensional particle simulations.

The physical algorithms and vector mathematics are implemented from scratch. SDL3 and Dear ImGui are used exclusively for visualization, input handling, and diagnostics.

## Project Motivation

This project explores how mathematical models of motion and collision can be implemented in a real-time simulation.

The main focus is physical correctness rather than graphics, especially collision timing, numerical precision, and reproducible experimental validation.

## Core Features

- Custom 2D vector mathematics
- Analytical Continuous Collision Detection (CCD)
- Earliest Time of Impact (TOI) processing
- Impulse-based collision response with configurable restitution at the algorithm level
- Inverse-mass-weighted penetration correction
- Multiple collision events within a single physics timestep
- Fixed timestep simulation with accumulator-based updates
- Exponential velocity damping
- Discrete boundary collision handling
- Real-time solver diagnostics
- Automated physics validation tests

## Simulation Architecture

The simulation operates independently of the rendering frequency using a fixed timestep of 1/60 seconds.

Each physics step consists of:

1. Searching all eligible body pairs for the earliest collision.
2. Advancing the simulation to the calculated Time of Impact.
3. Correcting penetration where necessary.
4. Applying the collision impulse.
5. Repeating collision detection for the remaining timestep.
6. Processing environment interactions and updating diagnostics.

The solver includes an iteration limit and tracks unprocessed simulation time to prevent infinite collision-processing loops.

## Numerical Methods

Circle-circle collision detection uses relative position and relative displacement to formulate a quadratic equation:

At² + Bt + C = 0

The earliest valid root determines the Time of Impact within the current physics step.

The implementation uses double-precision intermediate calculations, geometric contact tolerances, and a numerically more stable quadratic-root formulation. Body state is stored using single-precision floating-point values.

Collision response is calculated through normal impulses, inverse masses, and the coefficient of restitution.

## Experimental Validation

Six automated tests validate selected physical properties and simulation scenarios.

| Test                             | Result |
| -------------------------------- | ------ |
| Analytical Time of Impact        | PASS   |
| High-Speed Collision             | PASS   |
| Momentum and Energy              | PASS   |
| Position Correction              | PASS   |
| Multiple Collisions per Timestep | PASS   |
| Solver Stability                 | PASS   |

All six tests passed in both Debug and Release configurations with assertions enabled.

### Baseline Comparison

The original implementation (commit `08abf3e`) advanced objects before processing their predicted collision times, which could cause high-speed objects to pass through one another.

A controlled experiment was performed using identical initial conditions in both implementations.

| Metric             | Baseline | Improved |
| ------------------ | -------: | -------: |
| Final position A   |      108 |   100.08 |
| Final position B   |      102 |   109.92 |
| Final velocity A   |      500 |     -490 |
| Final velocity B   |     -500 |      490 |
| Collision resolved |       No |      Yes |

The improved implementation successfully resolves the collision at its calculated Time of Impact and processes the remaining simulation time.

The experiment is reproducible using `tests/CompareCCD.cpp`.

### Reproducing the Baseline Comparison

From the repository root in PowerShell:

```powershell
New-Item -ItemType Directory -Force build\baseline-src | Out-Null
git archive --format=tar --output=build\baseline-src.tar 08abf3e src
tar -xf build\baseline-src.tar -C build\baseline-src

c++ -std=c++17 -O2 -Ibuild\baseline-src\src tests\CompareCCD.cpp build\baseline-src\src\Physics.cpp -o build\CompareCCD-baseline.exe
c++ -std=c++17 -O2 -Isrc tests\CompareCCD.cpp src\Physics.cpp -o build\CompareCCD-current.exe

.\build\CompareCCD-baseline.exe
.\build\CompareCCD-current.exe
```

### Solver Stability Experiment

A deterministic simulation containing 36 circular bodies was executed for 600 physics steps at 60 Hz.

| Metric                                     |         Observed result |
| ------------------------------------------ | ----------------------: |
| Requested simulation time                  |              10 seconds |
| Actual simulation time                     | 10 seconds, as reported |
| Solver iteration limit hits                |                       0 |
| Maximum observed penetration after updates |                       0 |
| Maximum solver iterations per step         |                       4 |
| Configured iteration limit                 |                      32 |

These results demonstrate stable behavior under the tested conditions, rather than guaranteeing stability for arbitrary configurations.

## Project Structure

- `src/Vec2.h`: vector mathematics
- `src/Circle.h`: physical body representation
- `src/Physics.h` and `src/Physics.cpp`: collision detection and resolution algorithms
- `src/World.h`: simulation state and collision event processing
- `src/Renderer.h`: visualization
- `src/main.cpp`: application loop, input and diagnostics
- `tests/PhysicsTests.cpp`: automated validation
- `tests/CompareCCD.cpp`: controlled baseline comparison
- `third_party/imgui/`: Dear ImGui dependency

## Build and Run

### Prerequisites

- CMake 3.21 or newer
- A C++17 compiler: MSVC, GCC, or Clang
- Git (used by CMake FetchContent)
- Ninja is recommended for GCC/Clang builds
- Internet access for the first configure when SDL3 is obtained with FetchContent
- On Windows, a PowerShell or Developer Command Prompt environment and the Visual C++ Build Tools are required for MSVC builds

Dear ImGui remains vendored in `third_party/imgui`; it does not need separate installation.

By default, CMake pins and fetches the official SDL3 `release-3.4.10` tag. To use an installed SDL3 package instead, configure with `-DSDL3_USE_SYSTEM=ON`; the package must provide the `SDL3::SDL3` CMake target.

### Configure and build

From the repository root:

**Windows with Ninja/MSVC (Release):**

```powershell
cmake -S . -B build/windows-release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/windows-release --config Release
```

The executable is written to `build/windows-release/Custom2DPhysicalEngine.exe`.

**Windows with Visual Studio (x64 Release):**

```powershell
cmake -S . -B build/windows-x64 -A x64
cmake --build build/windows-x64 --config Release
```

The executable is written below `build/windows-x64/Release/Custom2DPhysicalEngine.exe`.

**GCC or Clang (Release):**

```sh
cmake -S . -B build/release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/release
```

The build copies the required shared runtime DLLs next to `Custom2DPhysicalEngine.exe` on Windows.

### Run

```powershell
.\build\windows-release\Custom2DPhysicalEngine.exe
```

Use `.\build\windows-x64\Release\Custom2DPhysicalEngine.exe` for a Visual Studio build. Use the target binary directory reported by Ninja or Visual Studio for other generator configurations. SDL3 and the application do not require a machine-specific installation for the default FetchContent build.

### Automated tests

The headless physics test target does not require SDL3 or Dear ImGui:

```sh
cmake -S . -B build/tests -DBUILD_APP=OFF -DBUILD_TESTING=ON
cmake --build build/tests
ctest --test-dir build/tests --output-on-failure
```

For a multi-config generator, add `-C Release` to the build and test commands.

Assertions are explicitly kept enabled for `physics_tests` across GCC, Clang, and MSVC.

### Windows portable package

After a Windows Release build with the app enabled:

```powershell
cmake --build build/windows-x64 --config Release --target package_windows_x64
```

This creates `build/windows-x64/Custom2DPhysicsEngine-windows-x64.zip`. The archive contains the executable, required runtime DLLs, and the SDL3 and Dear ImGui licenses where available.

## Current Limitations

- Collision geometry is limited to circular bodies.
- Collision detection uses pairwise searches with quadratic complexity.
- Boundary collisions are handled discretely rather than through continuous Time of Impact calculations.
- Complex simultaneous contacts are resolved sequentially.
- The bounded solver may leave part of a timestep unprocessed in difficult configurations.
- Simulation quantities use internal units rather than calibrated SI units.

## Future Work

- Broad-phase collision detection and performance benchmarking
- Continuous boundary collision detection
- Improved handling of simultaneous contacts
- Additional collision geometries
- Further numerical error analysis and experimental evaluation
