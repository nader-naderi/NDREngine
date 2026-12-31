# NDR Engine 1.0.0 — Foundry

A native C++20 engine foundation, built for Nader Naderi's transition from C#/Unity systems engineering to native game-engine engineering.

**Release scope:** a compact, dependency-light engine kernel and Windows rendering sandbox. This is a foundation release, not a feature-complete alternative to Unity or Unreal. The [December 31, 2026 CI run](https://github.com/nader-naderi/NDREngine/actions/runs/52945894999) on commit `c08f20c` verified Linux CMake Release build, core/headless tests and sanitizer checks; Windows CMake Debug and Release builds (including `ndr_sandbox.exe`) and 2/2 CTest cases in each configuration passed. This verifies compilation and headless/core behavior, **not interactive D3D11 rendering or frame rate**. Test the Windows sandbox on a real desktop before claiming GUI support.

## Run on your Windows workstation

Prerequisites: Windows 10/11 x64, Visual Studio with Desktop development with C++, Windows 10/11 SDK, CMake 3.20+ with support for your installed VS generator. No package manager, external asset pack, Unity, or additional graphics SDK required.

Extract this archive to a clean directory, e.g. `C:\MyWorks\CppProjects\NDR-Engine-1.0.0`.

### Option A — Visual Studio (recommended)

1. Select **File > Open > Folder**, then the extracted folder containing `CMakeLists.txt`.
2. Let Visual Studio configure CMake, select a Windows x64 configuration. If Visual Studio does not recognize the supplied VS 2022 preset, create a local CMake configuration for the installed version or use Option B.
3. Build the project; select `ndr_sandbox.exe` as startup target.
4. Launch with F5 (Debug) or Ctrl+F5. Release builds are recommended for performance measurements.
5. The console remains open for diagnostics. A window should show a procedural field of colored moving 3D bodies on a ground grid.

### Option B — PowerShell

From the repository root in a Developer PowerShell:

```powershell
.\tools\build-windows.ps1 -Configuration Release
.\build\windows\Release\ndr_sandbox.exe
```

If CMake chooses the wrong generator, inspect `cmake --help` and pass the exact installed generator name via `-Generator`. Use a fresh build directory (delete only the generated `build/windows` folder after closing Visual Studio) when changing generators.

The script builds all targets and runs CTest before you launch the sandbox. CMake links User32, Gdi32, D3D11, DXGI, and D3DCompiler and defines Unicode/NOMINMAX/WIN32_LEAN_AND_MEAN; no manual project-property edits are necessary.

| Key | Action |
|---|---|
| 1 / 2 / 3 | Replace the scene at a safe point: 1k / 10k / 50k moving bodies |
| Left / Right | Orbit camera |
| Up / Down | Zoom |
| Space | Pause/resume simulation |
| V | Toggle vsync (240 Hz soft limiter remains) |
| Escape / close window | Graceful termination |

## Headless and benchmark targets

```powershell
.\build\windows\Release\ndr_headless.exe --agents 10000 --ticks 600 --workers 0
.\build\windows\Release\ndr_headless.exe --agents 10000 --ticks 600 --workers 4
.\build\windows\Release\ndr_benchmark.exe
```

The headless executable advances an exact number of fixed ticks, without waiting on a window or wall clock. It prints a JSON record. Compare checksums for same-build serial/parallel results. Benchmark output is CSV; it measures CPU-only simulation with five trials and ten warm-up ticks per trial, not GPU rendering or full gameplay AI.

On Linux:
```bash
cmake -S . -B build/linux -DCMAKE_BUILD_TYPE=Release
cmake --build build/linux --parallel
ctest --test-dir build/linux --output-on-failure
./build/linux/ndr_headless --agents 10000 --ticks 600 --workers 4
./build/linux/ndr_benchmark
```

Or use the verified direct compiler path (GCC or compatible C++20 compiler):
```bash
bash tools/verify.sh
bash tools/verify.sh --sanitizers
```

## What's included

- Core: monotonic frame clock, fixed-step accumulator, delta clamping, bounded catch-up, dropped-time accounting and interpolated state.
- ECS: sparse-set storage, generation-checked entity handles, typed components and multi-component traversal.
- Memory: aligned, fixed-capacity linear arena for scratch allocations.
- Jobs: persistent FIFO worker pool with a synchronous range barrier, exception propagation and nested-worker serial fallback.
- Scene: deferred replacement API, seeded synthetic body simulation with boundary reflection and render snapshot extraction.
- Math/spatial: Vec3, AABB overlap, independent XZ uniform-grid radius-query utility.
- Windows: Win32 window/event lifecycle, resize, key state, focus loss handling, close request.
- Graphics: D3D11 device/context, flip-model swap chain, depth and render targets, embedded original HLSL, procedural cube mesh, instancing, directional shading, ground grid, orbit camera.
- Tools: headless CLI, benchmark, tests, CMake, Windows build script, source-only CI configuration.
- Documentation: architecture, verification and suggested study path.

See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md), [docs/VALIDATION.md](docs/VALIDATION.md), and [docs/LEARNING.md](docs/LEARNING.md).

## Explicit non-features

No editor, asset importer, skeletal animation, audio, scripting, network replication, navmesh, behavior trees, collision solver, PBR, shadow maps, Vulkan, GPU timestamp profiling, device-loss recovery, or production-ready game content. Bodies are synthetic independently moving objects, not autonomous AI combat units. The spatial grid is a reusable core utility, not yet integrated into body interaction. The benchmark does not establish a frame-rate result on your RTX 4060.

No third-party source files or assets are bundled; platform calls use the Windows SDK and the standard C++ library. Source distribution license is intentionally left undecided for the project owner. Do not publish the repository as open source until selecting a license and reviewing authorship disclosures.
