# Architecture and ownership

## Dependency graph

```mermaid
flowchart TD
    Sandbox --> Window[Win32 Window]
    Sandbox --> Clock[FrameClock / FixedStepper]
    Sandbox --> SceneManager
    Sandbox --> Renderer[D3D11 Renderer]
    Sandbox --> Jobs[JobSystem]
    Headless --> Scene
    Benchmark --> Scene
    SceneManager --> Scene
    Scene --> Registry[Generational sparse-set Registry]
    Scene --> Jobs
    Scene --> Math[Vec3 and AABB]
    Renderer --> Snapshot[Instance snapshot]
    Scene --> Snapshot
    Renderer --> D3D11[Windows SDK / D3D11 / DXGI]
    Arena[Scratch Arena]
    SpatialGrid --> Math
```

`ndr_core` is a static library with no Windows headers or rendering dependency.
Platform and renderer live exclusively in `platform/windows`. The app coordinates
the subsystems; rendering does not own simulation state. A future editor should
consume the same core interface, not move UI responsibilities into the registry.

## Runtime frame

1. Poll native messages and evaluate close/input.
2. Collect monotonic elapsed time (pause while minimized).
3. Commit any pending scene replacement between simulation/graphics operations.
4. Clamp input wall delta and advance up to the configured catch-up limit.
5. For each fixed tick, the scene borrows dense Body storage, dispatches disjoint
   chunks, and waits for all submitted jobs.
6. Build a read-only render snapshot using previous/current interpolation.
7. Resize render/depth views if needed, upload instances, clear, draw, present.
8. Update title diagnostics and enforce the soft frame-rate cap.

`FixedStepper` reports simulated time, residual time and dropped time separately.
With no pause and no exceptions, their sum approximately reconstructs elapsed
input time (floating-point rounding applies). Interpolation is visually one tick
behind. Clamp/drop behavior trades real-time synchronization for bounded work.

Scene switches are intentionally immediate only at the explicit commit point.
A paused session preserves the accumulator fraction; while minimized or occluded the
demo throttles and discards most wall time rather than simulate a runaway backlog.

## Ownership / invariants

| Owner | Owns | Rules |
|---|---|---|
| Sandbox stack | Window, renderer, jobs, scene manager | Reverse destruction order; renderer released before window |
| SceneManager | active and pending scene, unique_ptr | Only commit at a safe point; no references survive scene replacement |
| Registry | entity slots, free indices, type-erased pools | Handle validity requires matching slot generation; handles are registry-local |
| Pool | sparse lookup, dense entity/component arrays | Swap-erase changes ordering; structural modifications can invalidate borrows |
| JobSystem | threads, queue, packaged tasks | Destructor joins; callback exceptions propagate after all submitted chunks complete |
| Renderer | COM resources, GPU buffers, swap chain | Calls on owner thread; resize unbinds/releases back-buffer views before ResizeBuffers |
| Arena | fixed-size byte buffer | Reset is bulk invalidation; no automatic object destruction |
| SpatialGrid | copied positions and hash buckets | Rebuild publishes on success; result indices refer to input order at last rebuild |

No thread safety is promised for the registry, scene manager, window or renderer.
Only disjoint components (or independently synchronized data) may be changed by
workers. Do not call structural ECS operations while dense storage is borrowed,
even from another thread. `each` guards against structural changes during callback
iteration, while raw span lifetime remains the caller's responsibility. The job
system is a synchronous barrier abstraction, not a general task DAG. It is not safe
to destroy it while another thread submits work, or to destroy it from a worker.

Component types must be unqualified and noexcept-movable/destructible. Registry
pool types use RTTI. A retired slot is never reused when its generation is exhausted.
The arena returns untyped storage; if placement-constructing nontrivial objects,
call their destructors before reset. Grid queries use XZ distances, ignore Y and
return stable sorted input indices. Very large queries fall back to a linear scan.

## Graphics details

Cube vertex stream: position + normal, 36 non-indexed vertices. Instance stream:
position (12 B), scale (12 B), color (16 B), 40 B total. One instanced draw includes
the ground plane and moving bodies. The shader multiplies row vectors by a
row-major view-projection matrix uploaded via DirectXMath. The demo uses a
directional Lambert-style lighting term plus ambient contribution, not physically
based shading. The ground grid is generated in the pixel shader. Culling is disabled
for simplicity; depth testing remains enabled via the D3D11 default depth state.

The renderer tries a hardware device, then WARP if creation fails. WARP is for
compatibility, not a hardware-performance benchmark. Debug-layer creation falls
back without the debug flag if the SDK debugging component is missing.
No runtime device recreation is implemented; HRESULT failures terminate with a
clear diagnostic. Window resize is synchronous on the UI/render thread; dragging
the frame may temporarily pause updates due to Win32 modal message processing.

## Complexity and performance assumptions

- Entity lookup, component lookup and swap removal: expected O(1) (pool lookup uses hashing); entity destruction visits all registered component types.
- Dense simulation: O(N) per tick; current Body uses array-of-structs data.
- Grid rebuild: expected O(N); query cost depends on cells visited, candidates and output sorting; very broad queries are O(N).
- Instance extraction: O(N); instance upload O(N) per draw.
- Job scheduler: O(number of chunks) queue/future overhead; parallelism is useful only when work outweighs scheduling cost.

Serial execution may beat parallel execution for a cheap per-body workload, especially
under shared CPU quotas. This is measured in the included verification data.
Do not present same-build seeded checksum agreement as a cross-platform determinism guarantee.
