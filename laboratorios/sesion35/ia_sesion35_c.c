/* ia_sesion35_c.c - Fase 2: El Cientifico
 *
 * Pega aqui el codigo que te devolvio la IA, con la MISMA firma
 * que declara api_sesion35.h. No puede traer main().
 */
#include "api_sesion35.h"

#define MAX_REG_ENTEROS   6
#define MAX_REG_FLOTANTES 8

/* Registros de argumentos de la ABI System V x86-64, en orden. */
static const char *const REG_ENTEROS[MAX_REG_ENTEROS] = {
    "%rdi", "%rsi", "%rdx", "%rcx", "%r8", "%r9"
};

static const char *const REG_FLOTANTES[MAX_REG_FLOTANTES] = {
    "%xmm0", "%xmm1", "%xmm2", "%xmm3", "%xmm4", "%xmm5", "%xmm6", "%xmm7"
};

/* Devuelve el registro del argumento numero 'indice' (desde 0) de su banco.
 * 'f' = float/double (banco SSE); cualquier otro tipo se trata como
 * entero o puntero (banco de proposito general). */
const char *registro_argumento(int indice, char tipo) {
    if (indice < 0) {
        return "ninguno";
    }
    if (tipo == 'f') {
        return (indice < MAX_REG_FLOTANTES) ? REG_FLOTANTES[indice] : "pila";
    }
    return (indice < MAX_REG_ENTEROS) ? REG_ENTEROS[indice] : "pila";
}

/* Cuenta los argumentos que no caben en registros: los enteros que pasan
 * de 6 y los flotantes que pasan de 8, cada banco por separado. */
int en_pila(int total, int flotantes) {
    int enteros = total - flotantes;
    int pila = 0;

    if (enteros > MAX_REG_ENTEROS) {
        pila += enteros - MAX_REG_ENTEROS;
    }
    if (flotantes > MAX_REG_FLOTANTES) {
        pila += flotantes - MAX_REG_FLOTANTES;
    }
    return pila;
}

/* Complejidad:
 * registro_argumento: O(1).
 * en_pila: O(1). */
