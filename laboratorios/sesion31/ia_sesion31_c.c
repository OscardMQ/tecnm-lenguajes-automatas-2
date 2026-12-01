/* ia_sesion31_c.c - Fase 2: El Cientifico
 *
 * Pega aqui el codigo que te devolvio la IA, con la MISMA firma
 * que declara api_sesion31.h. No puede traer main().
 */
#include "api_sesion31.h"
#include <stdio.h>

/* Mnemonico AT&T de 64 bits para cada operador del TAC. */
const char *mnemonico(char op) {
    switch (op) {
        case '+': return "addq";
        case '-': return "subq";
        case '*': return "imulq";
        case '/': return "idivq";
        default:  return "nop";
    }
}

/* Ejecuta un cuadruplo "tN = A op B" con literales y devuelve el resultado.
 * Si el cuadruplo esta mal formado devuelve 0. */
long ejecutar_tac(const char *tac) {
    if (tac == NULL) return 0;

    char destino[32];
    long a = 0, b = 0;
    char op = 0;

    if (sscanf(tac, "%31s = %ld %c %ld", destino, &a, &op, &b) != 4) {
        return 0;
    }

    switch (op) {
        case '+': return a + b;
        case '-': return a - b;
        case '*': return a * b;
        case '/': return (b != 0) ? a / b : 0;
        default:  return 0;
    }
}
