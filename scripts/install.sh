#!/usr/bin/env bash
set -e

PREFIX="${PREFIX:-$HOME/.local}"
BIN_DIR="$PREFIX/bin"
LIB_DIR="$PREFIX/lib/wlang"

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

install_toolchain() {
  if command -v gcc >/dev/null 2>&1 && command -v as >/dev/null 2>&1 && command -v ld >/dev/null 2>&1 && [ -f /usr/include/stdio.h ]; then
    return 0
  fi

  echo "C toolchain (gcc, binutils, libc headers) not found or incomplete."

  SUDO=""
  if [ "$(id -u)" -ne 0 ]; then
    if command -v sudo >/dev/null 2>&1; then
      SUDO="sudo"
    else
      echo "Warning: 'sudo' not found and not running as root."
      echo "Please install 'gcc', 'binutils' (as/ld), and C standard library headers manually."
      return 0
    fi
  fi

  echo "Installing required system dependencies..."

  if command -v apt-get >/dev/null 2>&1; then
    $SUDO apt-get update && $SUDO apt-get install -y gcc binutils libc6-dev
  elif command -v dnf >/dev/null 2>&1; then
    $SUDO dnf install -y gcc binutils glibc-devel
  elif command -v pacman >/dev/null 2>&1; then
    $SUDO pacman -S --noconfirm gcc binutils
  elif command -v zypper >/dev/null 2>&1; then
    $SUDO zypper install -y gcc binutils glibc-devel
  elif command -v apk >/dev/null 2>&1; then
    $SUDO apk add gcc binutils musl-dev
  else
    echo "Warning: Could not detect package manager."
    echo "Please install 'gcc', 'binutils' (as/ld), and C standard library headers manually."
  fi
}

install_toolchain

echo "Installing Wlang to $PREFIX..."

mkdir -p "$BIN_DIR" "$LIB_DIR"

cp "$WL_BIN" "$BIN_DIR/wl"
chmod +x "$BIN_DIR/wl"

cp "$RTW_OBJ" "$LIB_DIR/rtw.o"
rm -rf "$LIB_DIR/std"
cp -r "$STD_DIR" "$LIB_DIR/std"

echo "Wlang installed successfully!"
echo "  Binary:  $BIN_DIR/wl"
echo "  Runtime: $LIB_DIR/rtw.o"
echo "  Stdlib:  $LIB_DIR/std"

case ":$PATH:" in
  *":$BIN_DIR:"*) ;;
  *)
    echo ""
    echo "Warning: $BIN_DIR is not in your PATH."
    echo "Add the following line to your ~/.bashrc or ~/.zshrc:"
    echo "  export PATH=\"$BIN_DIR:\$PATH\""
    ;;
esac
