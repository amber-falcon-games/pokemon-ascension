#!/usr/bin/env bash
# Open the talent tree editor (F048): a local web app at http://127.0.0.1:8765/ (this computer only).
# Usage: ./scripts/talent_editor.sh [--port N] [--no-browser]
# Needs only python3. Saving writes data/ascension/talent_editor.json, talent_trees.json and
# src/data/ascension/talent_trees.h (no Git commit). "Playtest in mGBA" builds build/talent-playtest/.
source "$(dirname "$0")/lib/common.sh"
case "${1:-}" in -h|--help) sed -n '2,5p' "$0"; exit 0 ;; esac
have python3 || die "python3 is needed (macOS: xcode-select --install, or brew install python)."
exec python3 -I "$ROOT/tools/ascension/talent_editor/server.py" "$@"
