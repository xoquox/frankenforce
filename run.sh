#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")"
if command -v sdl2-config >/dev/null && command -v cc >/dev/null && command -v make >/dev/null; then
  make
  exec ./frankenforce "$@"
fi
printf -v game_command '%q ' ./frankenforce "$@"
exec nix-shell --run "make && exec $game_command"
