/* ia_sesion33_c.c - Fase 2: El Cientifico
 *
 * Pega aqui el codigo que te devolvio la IA, con la MISMA firma
 * que declara api_sesion33.h. No puede traer main().
 */
#include "api_sesion33.h"
#include <stddef.h>

/* Calcula cuantas ranuras de derrame de 8 bytes necesita la funcion.
 * El numero se redondea a par para que el area de derrame mantenga
 * la alineacion de 16 bytes que exige la ABI x86-64. */
int ranuras_derrame(int vivas, int registros) {
    if (vivas <= registros) {
        return 0;
    }
    int exceso = vivas - registros;
    return (exceso + 1) & ~1;  /* redondeo a multiplo de 2 ranuras (16 bytes) */
}

/* Devuelve el indice del valor con el proximo uso mas lejano.
 * En caso de empate se queda el indice menor. Sin valores: -1. */
int victima_desalojo(const int *proximos, int n) {
    if (proximos == NULL || n <= 0) {
        return -1;
    }

    int victima = 0;
    for (int i = 1; i < n; i++) {
        if (proximos[i] > proximos[victima]) {
            victima = i;
        }
    }
    return victima;
}

/* Complejidad:
 * ranuras_derrame: O(1).
 * victima_desalojo: O(n), un solo recorrido del arreglo. */
