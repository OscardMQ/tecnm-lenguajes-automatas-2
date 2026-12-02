/* artesano_sesion33_c.c - Fase 1: El Artesano (sin IA)
 * Manejo de pila ante agotamiento de registros.
 *
 * Implementa lo que declara api_sesion33.h.
 * El harness compila este archivo junto con el suyo: no escribas main().
 */
#include "api_sesion33.h"
#include <stdio.h>
#include <string.h>

/* Solo se derraman los valores que no caben: max(vivas - registros, 0).
 * Una ranura por valor, ni una de mas. Redondear el marco a 16 bytes es
 * trabajo del prologo (sesion 34), no de este conteo. */
int ranuras_derrame(int vivas, int registros) {
    if (vivas <= 0) return 0;
    if (registros < 0) registros = 0;   /* registros negativos no dan ranuras extra */
    return (vivas > registros) ? vivas - registros : 0;   /* ya no se puede desbordar */
}

/* La victima es el valor cuyo proximo uso esta mas lejos (heuristica de Belady).
 * Con '>' estricto, en un empate se queda el indice menor. */
int victima_desalojo(const int *proximos, int n) {
    if (proximos == NULL || n <= 0) return -1;   /* agregado en la auditoria: n negativo tampoco tiene victima */

    int victima = 0;
    for (int i = 1; i < n; i++) {
        if (proximos[i] > proximos[victima]) victima = i;
    }
    return victima;
}
