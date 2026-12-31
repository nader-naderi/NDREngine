# NDR Engine — historical native C++ experimentation

This repository contains two distinct stages of engine development. They are intentionally documented separately to make the actual evidence clear.

| Branch | Scope |
| --- | --- |
| [main](https://github.com/nader-naderi/NDREngine/tree/main) | Historical 2021 Visual Studio engine/sandbox experiment. `NDREngine/src/Test.cpp` exposes a print function and `Sandbox/src/Application.cpp` calls it. This is a minimal foundation, not a complete engine. |
| [foundry-v1.0.0](https://github.com/nader-naderi/NDREngine/tree/foundry-v1.0.0) | Later native C++20 engine foundation, with CMake, clock, ECS storage, jobs, a headless simulation, tests and a Windows rendering sandbox. |

## Where to start
Read the Foundry [README and instructions](https://github.com/nader-naderi/NDREngine/blob/foundry-v1.0.0/README.md) and its architecture/validation docs.

## Honest validation status
The Foundry branch's [CI run](https://github.com/nader-naderi/NDREngine/actions/runs/52557144732) has Windows Debug/Release and portable Release tests passing. The Linux sanitizer job failed during compilation on a GCC array-bounds warning treated as an error; this is not a sanitizer runtime result. An actual renderer launch has not been independently verified.

The historic source and modern foundation are distinguishable; do not represent the later implementation as original 2021 work. The project is an engineering foundation, not a production-ready commercial game engine.
