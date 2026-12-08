/* artesano_sesion36_c.c - Fase 1: El Artesano (sin IA)
 * Instrucciones cmp, jmp y saltos condicionales.
 *
 * Implementa lo que declara api_sesion36.h.
 * El harness compila este archivo junto con el suyo: no escribas main().
 */
#include "api_sesion36.h"
#include <stdio.h>
#include <string.h>

int evaluar_salto(const char *operador, long a, long b) {
    if (operador == NULL) return 0;
    if (strcmp(operador, "<") == 0) return a < b;
    if (strcmp(operador, "<=") == 0) return a <= b;
    if (strcmp(operador, ">") == 0) return a > b;
    if (strcmp(operador, ">=") == 0) return a >= b;
    if (strcmp(operador, "==") == 0) return a == b;
    if (strcmp(operador, "!=") == 0) return a != b;
    return 0;
}

const char *salto_para(const char *operador, int con_signo) {
    if (operador == NULL) return "nop";
    if (strcmp(operador, "<") == 0) return con_signo ? "jl" : "jb";
    if (strcmp(operador, "<=") == 0) return con_signo ? "jle" : "jbe";
    if (strcmp(operador, ">") == 0) return con_signo ? "jg" : "ja";
    if (strcmp(operador, ">=") == 0) return con_signo ? "jge" : "jae";
    if (strcmp(operador, "==") == 0) return "je";
    if (strcmp(operador, "!=") == 0) return "jne";
    return "nop";
}
