#!/bin/sh
# Gera o BIBLIA98.EXE para Windows NT 4.0 PowerPC em WIN98/NTPPC. Precisa de docker (imagem devkitpro/devkitppc, pelo GCC),
# python3 e Open Watcom v2 (só os cabeçalhos do Windows). Uso: WATCOM=/pasta/do/open-watcom ./build.sh
set -e
: "${WATCOM:?aponte WATCOM para a pasta do Open Watcom}"
cd "$(dirname "$0")"; mkdir -p build
docker run --rm -u "$(id -u):$(id -g)" -v "$PWD/..:/src" -v "$WATCOM/h:/ow:ro" devkitpro/devkitppc:latest sh /src/NTPPC/compile.sh /src/NTPPC/build
python3 elf2pe.py build/BIBLIA98.elf imports.txt BIBLIA98.EXE ../BIBLIA98.RC
ls -l BIBLIA98.EXE
