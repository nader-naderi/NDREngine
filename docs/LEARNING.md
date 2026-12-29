# Engineering study track

This is AI-assisted reference source, supplied at the owner's request. It is not
evidence that the owner personally implemented every line. For a credible portfolio,
learn, modify, test and document the parts that become personal engineering work.

## Suggested mastery order

| Session | Inspect | Independent exercise |
|---|---|---|
| 1 | timing.hpp | Derive the accumulator invariant; implement integer tick accounting or improve timestamp metrics |
| 2 | ecs.hpp | Implement an entity command buffer and add stale-handle / deferred-delete tests |
| 3 | arena.hpp | Benchmark allocation patterns and add a typed lifetime-safe scratch adapter |
| 4 | jobs.hpp / jobs.cpp | Measure chunk granularity; implement a persistent batch barrier without one future per chunk |
| 5 | scene.hpp / scene.cpp | Implement scene-owned transform hierarchies or a versioned serialization format |
| 6 | spatial.hpp | Compare uniform-grid queries against brute-force with randomized test data |
| 7 | window.cpp | Explain WM_NCCREATE, callback trampoline, close semantics and message pump |
| 8 | renderer.cpp / shaders.hpp | Add GPU timestamp queries, mesh indices, frustum culling and material IDs |
| 9 | benchmarks | Benchmark on Legion i7-14650HX / RTX 4060 with Release x64, fixed settings and recorded driver/compiler |
| 10 | sandbox | Introduce grid-based neighbor avoidance, then build a reproducible agent-crowd demo |

## Proposed v1.1 development branches

- Runtime hardening: CMake/Windows verification, PIX/Visual Studio graphics debugging, device recovery, DPI handling.
- Core performance: measured SoA vs AoS, parallel scheduling improvements, tracked allocations.
- Scene tooling: real scene serialization, entity inspector, diagnostics.
- Rendering: indexed geometry, material pipeline, cameras, culling, GPU timings.
- Simulation: local avoidance, hierarchical navigation and AI budget scheduling.

Keep features small, independently testable and benchmarked. Publish actual limitations
and provenance in the README rather than claim a production-grade commercial engine.
