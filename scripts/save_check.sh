#!/usr/bin/env bash
# Release save check (F059): does a save made on the last release (or --from REF) load on this build
# with the same Pokémon and money? Builds this checkout first. Your own saves are never touched.
# Usage: ./scripts/save_check.sh [--from REF]
# Exit: 0 pass, 1 fail, 3 skipped (no headless emulator here, or no carry-forward release yet).
source "$(dirname "$0")/lib/common.sh"
cd "$ROOT"
"$ROOT/scripts/build.sh" >/dev/null || die "This checkout does not build: run ./scripts/build.sh"
python3 -I "$ROOT/tools/ascension/save_compat/save_check.py" "$@"
