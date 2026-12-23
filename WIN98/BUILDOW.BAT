@echo off
rem Open Watcom 1.9 ou v2 no Windows 98
wcl386 -q -cc -bt=nt -l=nt_win -w4 -os -s -fe=BIBLIA98.EXE BIBLIA98.C comctl32.lib
if errorlevel 1 goto fim
wrc -q -bt=nt -r BIBLIA98.RC -fo=BIBLIA98.RES
wrc -q -bt=nt BIBLIA98.RES BIBLIA98.EXE
:fim
