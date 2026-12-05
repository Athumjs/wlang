#!/usr/bin/env bash
set -e

# Define o diretório base (padrão: ~/.local, ou usa o PREFIX passado pelo usuário)
PREFIX="${PREFIX:-$HOME/.local}"
BIN_DIR="$PREFIX/bin"
LIB_DIR="$PREFIX/lib/wlang"

# Descobre a pasta raiz onde o pacote/repositório está, mesmo se o script for chamado de fora
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(dirname "$SCRIPT_DIR")"

# Detecta se os arquivos estão no formato de Release (bin/wl) ou build local (build/wl)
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

echo "Installing Wlang to $PREFIX..."

# Cria os diretórios de destino
mkdir -p "$BIN_DIR" "$LIB_DIR"

# Copia o binário, o runtime e a biblioteca padrão
cp "$WL_BIN" "$BIN_DIR/wl"
chmod +x "$BIN_DIR/wl"

cp "$RTW_OBJ" "$LIB_DIR/rtw.o"
rm -rf "$LIB_DIR/std"
cp -r "$STD_DIR" "$LIB_DIR/std"

echo "Wlang installed successfully!"
echo "  Binary:  $BIN_DIR/wl"
echo "  Runtime: $LIB_DIR/rtw.o"
echo "  Stdlib:  $LIB_DIR/std"

# Verifica se ~/.local/bin já está no PATH do usuário
case ":$PATH:" in
  *":$BIN_DIR:"*) ;;
  *)
    echo ""
    echo "Warning: $BIN_DIR is not in your PATH."
    echo "Add the following line to your ~/.bashrc or ~/.zshrc:"
    echo "  export PATH=\"$BIN_DIR:\$PATH\""
    ;;
esac
