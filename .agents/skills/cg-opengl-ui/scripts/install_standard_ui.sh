#!/usr/bin/env bash
set -euo pipefail

if [ "$#" -lt 1 ]; then
    echo "Uso: $0 <diretorio-do-projeto> [diretorio-do-projeto ...]" >&2
    exit 1
fi

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REF_DIR="$(cd "$SCRIPT_DIR/../references" && pwd)"

for proj in "$@"; do
    mkdir -p "$proj/include" "$proj/src"
    cp "$REF_DIR/GLDisplay.h" "$proj/include/GLDisplay.h"
    cp "$REF_DIR/GLDisplay.cpp" "$proj/src/GLDisplay.cpp"
    echo "[install_standard_ui] GUI padronizada instalada em: $proj"
done
