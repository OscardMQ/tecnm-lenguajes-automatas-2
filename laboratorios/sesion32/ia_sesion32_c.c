/* ia_sesion32_c.c - Fase 2: El Cientifico
 *
 * Pega aqui el codigo que te devolvio la IA, con la MISMA firma
 * que declara api_sesion32.h. No puede traer main().
 */
#include "api_sesion32.h"
#include <stdlib.h>

/* Registros de trabajo reservados para el patron load-op-store. */
static const char *registros[] = {"%rax", "%rbx", "%r10", "%r11"};
#define NUM_REGISTROS 4

/* Devuelve el desplazamiento en el marco de pila del temporal tN:
 * -8 * (N + 1). Si el nombre no es valido devuelve 0. */
int slot_temporal(const char *temporal) {
    if (temporal == NULL || temporal[0] != 't') {
        return 0;
    }

    char *fin;
    long n = strtol(temporal + 1, &fin, 10);
    if (fin == temporal + 1 || *fin != '\0') {
        return 0;  /* no hay digitos o sobra texto */
    }

    return (int)(-8 * (n + 1));
}

/* Devuelve el registro de trabajo para el indice dado, o "ninguno". */
const char *registro_de_trabajo(int indice) {
    if (indice >= NUM_REGISTROS) {
        return "ninguno";
    }
    return registros[indice];
}

/* Complejidad:
 * slot_temporal: O(k), con k el numero de digitos del nombre.
 * registro_de_trabajo: O(1). */
