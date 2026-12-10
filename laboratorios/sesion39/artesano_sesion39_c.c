/* artesano_sesion39_c.c - Fase 1: El Artesano (sin IA)
 * Inspección de tiempos y fugas de memoria.
 *
 * Implementa lo que declara api_sesion39.h.
 * El harness compila este archivo junto con el suyo: no escribas main().
 */
#include "api_sesion39.h"
#include <stdio.h>
#include <string.h>

int bloques_arena(int objetos, int tamano, int bloque) {
    if (objetos < 0 || tamano <= 0 || bloque <= 0) {
        return -1;
    }

    if (objetos == 0) {
        return 0;
    }

    long long total = (long long)objetos * (long long)tamano;
    long long necesarios = total / bloque;
    long long sobrante = total % bloque;

    if (sobrante > 0) {
        necesarios = necesarios + 1;
    }

    return (int)necesarios;
}

int fugas_en_log(const char *log) {
    if (log == NULL) {
        return -1;
    }

    int vivas = 0;
    int i = 0;

    while (log[i] != '\0') {
        if (log[i] == ' ') {
            i++;
            continue;
        }

        char evento = log[i];
        char siguiente = log[i + 1];

        if (siguiente != ' ' && siguiente != '\0') {
            return -1;
        }

        if (evento == 'm') {
            vivas++;
        } else if (evento == 'f') {
            vivas--;
            if (vivas < 0) {
                return -1;
            }
        } else {
            return -1;
        }

        i++;
    }

    return vivas;
}
