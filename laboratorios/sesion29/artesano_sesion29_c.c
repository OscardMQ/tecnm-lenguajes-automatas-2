/* artesano_sesion29_c.c - Fase 1: El Artesano (sin IA)
 * Eliminacion de codigo inalcanzable.
 *
 * Implementa lo que declara api_sesion29.h.
 * El harness compila este archivo junto con el suyo: no escribas main().
 */
#include "api_sesion29.h"
#include <string.h>

/* Una etiqueta termina en ':' (L1:). Siempre es alcanzable: alguien puede saltar ahi. */
static int es_etiqueta(const char *s) {
    size_t k = strlen(s);
    return k > 1 && s[k - 1] == ':';
}

/* Solo los saltos incondicionales cortan el flujo. "IFFALSE a GOTO L1" tambien
 * dice GOTO, pero si no salta sigue con la linea de abajo, asi que no cuenta. */
static int corta_flujo(const char *s) {
    if (strncmp(s, "GOTO ", 5) == 0) return 1;
    return strcmp(s, "RETURN") == 0
        || strncmp(s, "RETURN ", 7) == 0;                 /* agregado en la auditoria: RETURN con valor (sesion 26) */
}

/* Compacta en el mismo arreglo: w es donde escribo y r lo que leo (w <= r). */
int eliminar_muerto(char lineas[][64], int n) {
    if (lineas == NULL || n <= 0) return 0;

    int w = 0, muerto = 0;
    for (int r = 0; r < n; r++) {
        if (es_etiqueta(lineas[r])) muerto = 0;          /* la etiqueta revive la zona */
        if (muerto) continue;                             /* inalcanzable: no se copia */
        if (w != r) memcpy(lineas[w], lineas[r], 64);     /* si w == r no copio sobre si misma */
        if (corta_flujo(lineas[w])) muerto = 1;
        w++;
    }
    for (int i = w; i < n; i++) lineas[i][0] = '\0';      /* lo que sobra queda vacio, sin copias viejas */
    return w;
}
