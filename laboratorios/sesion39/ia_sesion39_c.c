/* ia_sesion39_c.c - Fase 2: El Cientifico
 *
 * Pega aqui el codigo que te devolvio la IA, con la MISMA firma
 * que declara api_sesion39.h. No puede traer main().
 */
#include <ctype.h>
#include <stddef.h>
#include "api_sesion39.h"

int bloques_arena(int objetos, int tamano, int bloque)
{
    if (objetos <= 0)
        return 0;
    if (tamano <= 0 || bloque < tamano)
        return -1; /* el objeto no cabe en un bloque: no hay arena posible */

    int por_bloque = bloque / tamano; /* un objeto no se parte entre bloques */
    return objetos / por_bloque + (objetos % por_bloque != 0);
}

int fugas_en_log(const char *log)
{
    if (log == NULL)
        return -1;

    int vivas = 0;
    for (const char *p = log; *p != '\0'; p++) {
        if (isspace((unsigned char)*p))
            continue;
        if ((*p != 'm' && *p != 'f') ||
            (p[1] != '\0' && !isspace((unsigned char)p[1])))
            return -1; /* el token no es exactamente "m" ni "f" */
        vivas += (*p == 'm') ? 1 : -1;
        if (vivas < 0)
            return -1; /* se libera algo que nunca se reservó */
    }
    return vivas;
}
