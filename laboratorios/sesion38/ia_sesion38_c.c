/* ia_sesion38_c.c - Fase 2: El Cientifico
 *
 * Pega aqui el codigo que te devolvio la IA, con la MISMA firma
 * que declara api_sesion38.h. No puede traer main().
 */
#include <ctype.h>
#include <stddef.h>
#include "api_sesion38.h"

int codigo_salida(int retorno_main)
{
    /* Pasar el valor a unsigned está bien definido (módulo 2^N), así que el
       recorte de negativos no depende de cómo represente la plataforma un int con signo. */
    return (int)((unsigned int)retorno_main & 0xFFu);
}

int simbolos_sin_resolver(const char *tabla)
{
    int cuenta = 0;
    const char *p = tabla;

    if (tabla == NULL)
        return 0;

    while (*p != '\0') {
        while (*p != '\0' && isspace((unsigned char)*p))
            p++;
        const char *inicio = p;
        while (*p != '\0' && !isspace((unsigned char)*p))
            p++;
        if (p - inicio >= 2 && p[-2] == ':' && p[-1] == 'U')
            cuenta++;
    }
    return cuenta;
}
