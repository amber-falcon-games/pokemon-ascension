# Testing and Mac quickstart

Status: planned, not verified.

Verification environments: Claude may work in a Linux cloud container, which can build the ROM and run the upstream automated tests (`make`, `make check`, using Ubuntu's `gcc-arm-none-eabi`/`libnewlib-arm-none-eabi`). Apple Silicon setup, doctor and play scripts (F002, F005) and all manual playtests must be verified on the owner's Mac, either by the owner following exact instructions or by a local Claude Code session. Every evidence record states which environment produced it.
 Claude must inspect Apple Silicon environment, official upstream macOS instructions, installed Xcode command-line tools, Homebrew dependencies, devkitARM and mGBA. Pin compatible versions; request privileged changes. Document exact setup after testing from fresh checkout. Do not assume native compatibility or hardcode user paths.

Planned scripts (not yet implemented):
- ./scripts/setup.sh — idempotent setup; prerequisites and clear failures.
- ./scripts/doctor.sh — architecture, toolchain/version and emulator checks.
- ./scripts/build.sh — reproducible compile; print output path; no stale ROM on failure.
- ./scripts/test.sh — upstream automated tests plus project regression; nonzero on failures; distinguish skips.
- ./scripts/play.sh — successful build then open mGBA; document controls and save location.
- ./scripts/play.sh --lab — debug build directly to Battle Lab.
- ./scripts/play.sh --scenario LAB-001 — select reproducible scenario; verify supported mechanism.
- ./scripts/status.sh — current feature, next task, blockers and last known good version.

After F006 run baseline boot/new game/battle/save/load smoke tests. After F013 verify Lab team configuration, start, reset, save/load scenarios, no campaign mutation and release exclusion. Add feature-specific tests for command validity, RNG determinism, AI parity, resource bounds, invalidation, reaction ordering, loop termination, switch and evolution state. Record exact build hash, test commands, results, skipped tests, resource deltas and manual acceptance. Keep debug and campaign saves isolated. CI should run build/test without public ROM artifacts. Use upstream tooling first; confirm actual workflows before claiming functionality.


## Release save check (F059)
`./scripts/save_check.sh [--from REF]` builds REF (default: the latest `v*` tag), makes a save on it headlessly and loads that save on the current build. Exit 0 pass, 1 fail, 3 skipped (no libmgba, or REF older than 0.11.0). Needs libmgba (`brew install mgba` on the Mac, `libmgba-dev` on Linux). `scripts/release.sh` runs it before tagging.
