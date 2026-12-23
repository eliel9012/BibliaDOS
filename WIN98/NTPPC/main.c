/* main.c: o programa inteiro num arquivo só, como o porte para Windows NT PowerPC precisa.
 * Cuidado ao mexer no BIBLIA98.C: no NT, um argumento de 8 bytes (POINT por valor, double, __int64) começa num registrador ímpar, e o
 * GCC não pula o registrador. PtInRect, ChildWindowFromPoint e parecidas chegariam tortas ao Windows; o BIBLIA98.C não as usa. */
#include "BIBLIA98.C"
#include "crt.c"
