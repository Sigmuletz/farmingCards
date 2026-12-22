#!/usr/bin/env bash
# Builds the web version, serves it locally and opens it in the browser.
#
#   ./play.sh              build and play
#   ./play.sh --shortcut   from WSL: put a launcher on the Windows desktop
set -eo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")"

fail() {
  echo "Error: $*" >&2
  exit 1
}

create_shortcut() {
  [ -n "$WSL_DISTRO_NAME" ] || fail "--shortcut only works inside WSL."
  local powershell desktop launcher
  powershell=$(command -v powershell.exe ||
    echo /mnt/c/Windows/System32/WindowsPowerShell/v1.0/powershell.exe)
  desktop=$("$powershell" -NoProfile -Command \
    "[Console]::OutputEncoding = [Text.Encoding]::UTF8; [Environment]::GetFolderPath('Desktop')" \
    </dev/null | tr -d '\r') || fail "could not run Windows PowerShell from WSL."
  [ -n "$desktop" ] || fail "could not find the Windows desktop folder."
  launcher="$(wslpath -u "$desktop")/Farming Cards.bat"
  # --exec skips the login shell, so the path needs no shell quoting.
  printf '%s\r\n' \
    '@echo off' \
    'title Farming Cards' \
    "wsl.exe -d \"$WSL_DISTRO_NAME\" --exec bash \"$PWD/play.sh\"" \
    'if errorlevel 1 pause' > "$launcher"
  echo "Created \"Farming Cards.bat\" on your Windows desktop. Double-click it to play."
}

case "$1" in
  "") ;;
  --shortcut) create_shortcut; exit ;;
  *) fail "unknown option $1. Usage: ./play.sh [--shortcut]" ;;
esac

# Load Emscripten unless this terminal already has it.
if ! command -v emcc >/dev/null || [ -z "$EMSDK" ]; then
  emsdk_env="${EMSDK:-$HOME/emsdk}/emsdk_env.sh"
  [ -f "$emsdk_env" ] || fail "Emscripten not found at $emsdk_env. Install it there or set EMSDK to its folder."
  EMSDK_QUIET=1 source "$emsdk_env"
  command -v emcc >/dev/null || fail "Emscripten is not activated. Run ./emsdk activate in its folder."
fi

[ -f build/web/build.ninja ] || cmake --preset web
cmake --build --preset web

exec python3 tools/serve.py build/web
