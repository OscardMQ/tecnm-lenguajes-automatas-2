/* ia_sesion29_c.c - Fase 2: El Cientifico
 *
 * Pega aqui el codigo que te devolvio la IA, con la MISMA firma
 * que declara api_sesion29.h. No puede traer main().
 */
#include "api_sesion29.h"
#include <string.h>

/* Devuelve 1 si la instruccion es una etiqueta (termina en ':'). */
static int es_etiqueta(const char *instr) {
    size_t len = strlen(instr);
    return len > 0 && instr[len - 1] == ':';
}

/* Devuelve 1 si la instruccion transfiere el control de forma incondicional. */
static int es_salto_incondicional(const char *instr) {
    return strstr(instr, "GOTO") != NULL || strncmp(instr, "RETURN", 6) == 0;
}

int eliminar_muerto(char lineas[][64], int n) {
    if (lineas == NULL || n <= 0) return 0;

    int destino = 0;
    int inalcanzable = 0;

    for (int i = 0; i < n; i++) {
        /* Una etiqueta puede recibir el control: termina la zona inalcanzable. */
        if (es_etiqueta(lineas[i])) {
            inalcanzable = 0;
        }
        if (inalcanzable) {
            continue;
        }
        if (destino != i) {
            memmove(lineas[destino], lineas[i], sizeof lineas[i]);
        }
        destino++;
        if (es_salto_incondicional(lineas[destino - 1])) {
            inalcanzable = 1;
        }
    }
    return destino;
}
