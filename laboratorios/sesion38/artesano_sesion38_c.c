/* artesano_sesion38_c.c - Fase 1: El Artesano (sin IA)
 * Llamada a ensamblador as y enlazador gcc.
 *
 * Implementa lo que declara api_sesion38.h.
 * El harness compila este archivo junto con el suyo: no escribas main().
 */
#include "api_sesion38.h"
#include <stdio.h>
#include <string.h>

int codigo_salida(int retorno_main) {
    int resultado = retorno_main & 0xFF;
    return resultado;
}

int simbolos_sin_resolver(const char *tabla) {
    if (tabla == NULL) {
        return 0;
    }

    int contador = 0;
    int i = 0;

    while (tabla[i] != '\0') {
        if (tabla[i] == ':') {
            if (tabla[i + 1] == 'U') {
                char despues = tabla[i + 2];
                if (despues == ' ' || despues == '\0') {
                    contador++;
                }
            }
        }
        i++;
    }

    return contador;
}
