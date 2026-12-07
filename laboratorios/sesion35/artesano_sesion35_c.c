/* artesano_sesion35_c.c - Fase 1: El Artesano (codigo escrito por Claude, con IA)
 * Mapeo a registros RDI, RSI, RDX, RCX, R8, R9.
 *
 * Implementa lo que declara api_sesion35.h.
 * El harness compila este archivo junto con el suyo: no escribas main().
 */
#include "api_sesion35.h"
#include <stdio.h>
#include <string.h>

/* Los dos bancos de System V, cada uno con su propio contador. */
static const char *const ENTEROS[6] = {"%rdi", "%rsi", "%rdx", "%rcx", "%r8", "%r9"};
static const char *const FLOTANTES[8] = {"%xmm0", "%xmm1", "%xmm2", "%xmm3",
                                         "%xmm4", "%xmm5", "%xmm6", "%xmm7"};

/* indice = posicion del argumento dentro de su banco, desde 0.
 * El contrato no dice que hacer con un indice negativo o un tipo que no
 * sea 'e' ni 'f': regreso "ninguno" para que el error se note. */
const char *registro_argumento(int indice, char tipo) {
    if (indice < 0) return "ninguno";
    if (tipo == 'e') return indice < 6 ? ENTEROS[indice] : "pila";
    if (tipo == 'f') return indice < 8 ? FLOTANTES[indice] : "pila";   /* el noveno flotante es el indice 8 */
    return "ninguno";
}

/* Los enteros son total - flotantes; cada banco se desborda por separado.
 * Una firma imposible (negativos o mas flotantes que argumentos) da -1. */
int en_pila(int total, int flotantes) {
    if (total < 0 || flotantes < 0 || flotantes > total) return -1;

    int enteros = total - flotantes;
    int pila = 0;
    if (enteros > 6) pila += enteros - 6;
    if (flotantes > 8) pila += flotantes - 8;
    return pila;
}
