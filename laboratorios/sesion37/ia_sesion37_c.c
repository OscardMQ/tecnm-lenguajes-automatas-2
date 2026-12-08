/* ia_sesion37_c.c - Fase 2: El Cientifico
 *
 * Pega aqui el codigo que te devolvio la IA, con la MISMA firma
 * que declara api_sesion37.h. No puede traer main().
 */
#include <stddef.h>
#include <stdio.h>

#include "api_sesion37.h"

/* Plantilla del ensamblador: %s es el nombre, %d el valor de retorno. */
static const char PLANTILLA[] =
    ".text\n"
    ".globl %s\n"
    "%s:\n"
    "pushq %%rbp\n"
    "movq %%rsp, %%rbp\n"
    "movq $%d, %%rax\n"
    "leave\n"
    "ret\n";

int emitir_funcion(const char *nombre, int retorno, char *salida, int cap)
{
    if (nombre == NULL || salida == NULL || cap <= 0) {
        return -1;
    }

    /* Primero se mide sin escribir, para no dejar salida a medias. */
    int largo = snprintf(NULL, 0, PLANTILLA, nombre, nombre, retorno);
    if (largo < 0 || largo >= cap) { /* >= porque falta contar el '\0' */
        return -1;
    }

    int escritos = snprintf(salida, (size_t)cap, PLANTILLA,
                            nombre, nombre, retorno);
    return escritos == largo ? 0 : -1;
}
