/* artesano_sesion34_c.c - Fase 1: El Artesano (codigo escrito por Claude, con IA)
 * Configuración de punteros RBP y RSP.
 *
 * Implementa lo que declara api_sesion34.h.
 * El harness compila este archivo junto con el suyo: no escribas main().
 */
#include "api_sesion34.h"
#include <limits.h>
#include <stdio.h>
#include <string.h>

/* El call ya empujo la direccion de regreso (8 bytes) y el prologo empujo
 * %rbp (8 bytes): entre los dos son 16, asi que ahi la pila vuelve a estar
 * alineada. Lo que la desalinea son los k registros callee-saved (8 bytes
 * cada uno). Por eso 8*k + N tiene que ser multiplo de 16, y N tiene que
 * cubrir las locales: se redondea locales + 8*k hacia arriba a 16 y se le
 * quitan otra vez los 8*k. Las cuentas van en long long para no desbordar. */
int marco_alineado(int locales, int callee_saved) {
    if (locales < 0 || callee_saved < 0) return -1;   /* el harness no prueba callee_saved negativo */

    long long empujados = 8LL * callee_saved;
    long long total = (long long)locales + empujados;
    long long n = (total + 15) / 16 * 16 - empujados;
    if (n > INT_MAX) return -1;   /* subq solo acepta un inmediato de 32 bits con signo */
    return (int)n;
}

/* leave hace movq %rbp, %rsp y popq %rbp en una sola instruccion;
 * ret saca la direccion de regreso y salta a ella. */
const char *epilogo(void) {
    return "leave; ret";
}
