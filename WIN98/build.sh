#!/bin/sh
# Compila no Linux ou no macOS com o Open Watcom v2: WATCOM=/caminho/open-watcom-v2 ./build.sh
set -e
cd "$(dirname "$0")"
: "${WATCOM:?defina WATCOM}"
case "$(uname -sm)" in
    "Darwin arm64") BIN=armo64 ;;
    Darwin*) BIN=bino64 ;;
    *) BIN=binl64 ;;
esac
export PATH="$WATCOM/$BIN:$WATCOM/binl:$PATH" INCLUDE="$WATCOM/h:$WATCOM/h/nt"
wcl386 -q -cc -bt=nt -l=nt_win -w4 -os -s -fe=BIBLIA98.EXE BIBLIA98.C comctl32.lib
wrc -q -bt=nt -r BIBLIA98.RC -fo=BIBLIA98.RES
wrc -q -bt=nt BIBLIA98.RES BIBLIA98.EXE
rm -f BIBLIA98.o BIBLIA98.obj BIBLIA98.RES
ls -l BIBLIA98.EXE
