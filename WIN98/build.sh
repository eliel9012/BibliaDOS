#!/bin/sh
# Compila no Linux com o Open Watcom v2: WATCOM=/caminho/open-watcom-v2 ./build.sh
set -e
cd "$(dirname "$0")"
: "${WATCOM:?defina WATCOM}"
export PATH="$WATCOM/binl64:$WATCOM/binl:$PATH" INCLUDE="$WATCOM/h:$WATCOM/h/nt"
wcl386 -q -cc -bt=nt -l=nt_win -w4 -os -s -fe=BIBLIA98.EXE BIBLIA98.C
wrc -q -bt=nt -r BIBLIA98.RC -fo=BIBLIA98.RES
wrc -q -bt=nt BIBLIA98.RES BIBLIA98.EXE
rm -f BIBLIA98.o BIBLIA98.obj BIBLIA98.RES
ls -l BIBLIA98.EXE
