# Release validation record — 1.0.0

## Executed locally

- Native Linux GCC C++20 compilation for portable library, test, headless and benchmark programs using `-Wall -Wextra -Wpedantic -Werror`.
- Core unit suites and headless simulation smoke check: see `verification/test-log.txt`.
- AddressSanitizer and UndefinedBehaviorSanitizer: see the same log. LeakSanitizer could not operate under this execution environment's tracing restrictions; tests were rerun with `ASAN_OPTIONS=detect_leaks=0`. Leak checking is therefore not verified here.
- Same-build serial vs parallel checksum checks (unit test and benchmark).
- CPU-only benchmark: see `verification/cpu-benchmark.csv`; host information in `verification/host.txt`. Results are from the development container, not the owner's computer.

## Not executed here

- CMake configure/build/CTest: CMake executable was unavailable; direct GCC builds were used instead.
- Windows/MSVC compilation, DirectX shader compilation, graphical runtime, debug layer, and Windows acceptance tests: Windows SDK and a Windows GPU environment were unavailable.
- GitHub Actions: workflow is supplied but has not been run on a repository.
- LeakSanitizer, ThreadSanitizer, long-duration testing, cross-platform determinism, GPU performance.

## Windows release gate (local)

1. Build Debug x64 and Release x64 with the provided PowerShell script or Visual Studio.
2. Confirm CTest passes both configurations.
3. In Debug, ensure shader compilation succeeds and inspect D3D11 output/debug layer.
4. Run sandbox on hardware, verify moving cubes, camera controls, 1/2/3 scene replacement, pause/resume and VSync.
5. Resize repeatedly, minimize/restore, Alt+Tab, close by Escape and by window control.
6. Run headless serial/parallel with identical seeds/workloads and compare checksums.
7. Run benchmark in Release; record CPU, GPU, OS, SDK, compiler, driver, worker count and configuration.
8. Report compile errors, HRESULT diagnostics or benchmark CSV before representing this as a verified Windows release.

## Regression policy

Any new structural ECS change should add stale-handle, swap-erase, exception-safety,
and iteration-lifetime tests. Every scheduling change should add coverage, barrier,
exception propagation and reproducibility tests. Keep GPU behavior verified separately;
CPU tests alone cannot establish rendering correctness.

## Observed benchmark result

Median of five trials, each 120 simulation ticks after warm-up:

| Bodies | Serial (0 workers) | 8 workers | Same-build checksum |
|---:|---:|---:|---|
| 10,000 | 6.436 ms | 33.850 ms | e4011993a51ca14d |
| 100,000 | 28.355 ms | 52.588 ms | f231d510791122a8 |

These numbers are total measured CPU time across 120 ticks on the supplied hosted
Linux environment, not frame times or GPU measurements. Parallel execution was
slower for both simple integration workloads. Higher-cost agent simulation may
benefit from parallel execution, but that is a hypothesis, not a result.
The separate 600-tick headless comparison also matched checksums.
