#!/usr/bin/env bash
set -e

PREFIX="${PREFIX:-$HOME/.local}"

if [ -z "$PREFIX" ] || [ "$PREFIX" = "/" ]; then
  echo "Error: Invalid PREFIX '$PREFIX'."
  exit 1
fi

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(dirname "$SCRIPT_DIR")"

if [ -f "$ROOT_DIR/bin/wl" ]; then
  WL_BIN="$ROOT_DIR/bin/wl"
  RTW_OBJ="$ROOT_DIR/lib/wlang/rtw.o"
  STD_DIR="$ROOT_DIR/lib/wlang/std"
elif [ -f "$ROOT_DIR/build/wl" ]; then
  WL_BIN="$ROOT_DIR/build/wl"
  RTW_OBJ="$ROOT_DIR/build/rtw.o"
  STD_DIR="$ROOT_DIR/build/std"
else
  echo "Error: Could not find compiled 'wl' binary."
  echo "If you are building from source, run 'cmake -B build && cmake --build build' first."
  exit 1
fi

if [ ! -f "$RTW_OBJ" ] || [ ! -d "$STD_DIR" ]; then
  echo "Error: Incomplete build or package (missing rtw.o or std directory)."
  exit 1
fi

check_toolchain() {
  if command -v cc >/dev/null 2>&1 && command -v as >/dev/null 2>&1; then
    return 0
  else
    echo "Warning: C toolchain (cc/gcc, binutils, libc headers) not found or incomplete."
    echo "Please install them using your system package manager before using 'wl':"
    echo "  Debian/Ubuntu: sudo apt update && sudo apt install -y gcc binutils libc6-dev"
    echo "  Arch Linux:    sudo pacman -Syu gcc binutils"
    echo "  Fedora:        sudo dnf install -y gcc binutils glibc-devel"
    echo "  Alpine:        sudo apk add gcc binutils musl-dev"
    echo ""
    return 0
  fi
}

check_toolchain

BIN_DIR="$PREFIX/bin"
LIB_DIR="$PREFIX/lib/wlang"

mkdir -p "$BIN_DIR" "$LIB_DIR"

cp "$WL_BIN" "$BIN_DIR/wl"
chmod +x "$BIN_DIR/wl"

cp "$RTW_OBJ" "$LIB_DIR/rtw.o"

if [ -n "$LIB_DIR" ] && [ "$LIB_DIR" != '/' ]; then
  rm -rf "$LIB_DIR/std"
fi

cp -r "$STD_DIR" "$LIB_DIR/std"

case ":$PATH:" in
  *":$BIN_DIR:"*) ;;
  *)
    echo "Warning: $BIN_DIR is not in your PATH."
    ;;
esac
