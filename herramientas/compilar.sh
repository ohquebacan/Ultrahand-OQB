#!/usr/bin/env bash
# Compila ovlmenu.ovl en Docker.  Uso: herramientas/compilar.sh [clean]
# Se monta en /uh porque los Makefile de devkitPro no aceptan carpetas con espacios.
set -euo pipefail
DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
docker image inspect oqb-ultrahand:2 >/dev/null 2>&1 || docker build -t oqb-ultrahand:2 "${DIR}/herramientas"
docker run --rm -v "${DIR}:/uh" -w /uh oqb-ultrahand:2 bash -lc "make ${1:-}"
