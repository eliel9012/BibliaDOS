@echo off
rem Dev-C++ 4.9.9.2 (GCC 3.4) no Windows 98
windres BIBLIA98.RC -O coff -o BIBRES.O
gcc -x c -Wall -O2 -s -o BIBLIA98.EXE BIBLIA98.C -x none BIBRES.O -mwindows -lcomctl32
