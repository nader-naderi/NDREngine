# Foundry hardening validation (2026-12-31)

This isolated branch starts at Foundry commit `a3813583f9ee3a8a09ac0fff241312f1b3a846cb`. It leaves the original Foundry branch and main unchanged.

## Diagnosed failure

[Previous CI run 52557144732](https://github.com/nader-naderi/NDREngine/actions/runs/52557144732): the portable Release CTest and Windows Debug/Release CTest passed, but the strict verification script failed during compilation. GCC 15's inlined vector copy followed by appending an invalid sixth position was reported as an array-bounds diagnostic under `-Werror`. This was a build-time diagnostic, not a sanitizer runtime finding.

Commit `44e6570f308535a98496b643b2cfb859663061e6` constructs the invalid six-element fixture directly, without changing warning flags or bypassing the exception assertion. The engine's runtime code is unchanged. The suite also checks exact old-index preservation for failed X/Z rebuilds, rejects infinite radii, compares indexed and broad-query results to deterministic direct-scan results, and clears the previous index on an empty rebuild.

## Executed on GitHub Actions

[Run 52942668473](https://github.com/nader-naderi/NDREngine/actions/runs/52942668473) on the code commit above:

| Check | Result |
| --- | --- |
| Linux GCC 15.2.0 Release CMake compile + CTest | 2/2 passed |
| Linux strict direct compilation with existing `-Werror` | Passed |
| Direct unit suite | 6 suites / 24,082 checks passed |
| AddressSanitizer + UndefinedBehaviorSanitizer execution | 6 suites / 24,082 checks passed |
| Windows MSVC 19.52 Debug x64 compile + CTest | 2/2 passed |
| Windows MSVC 19.52 Release x64 compile + CTest | 2/2 passed |

Headless smoke: 3,000 agents, 120 ticks, two workers; checksum `d119268f03d6f9a0` on this CI run. A single observed checksum is not a cross-platform guarantee.

## Scope and next gate

No renderer window, GPU performance, visual output, ThreadSanitizer, explicit standalone leak test or long-duration acceptance run was performed. See [the original validation record](VALIDATION.md) for historical local checks and the separate graphical Windows release gate. This is a verified CPU/test-build improvement, not a claim that the graphical engine is ready for release.
