/* artesano_sesion37_c.c - Fase 1: El Artesano (sin IA)
 * Conexión de Frontend, TAC y Backend.
 *
 * Implementa lo que declara api_sesion37.h.
 * El harness compila este archivo junto con el suyo: no escribas main().
 */
#include "api_sesion37.h"
#include <stdio.h>
#include <string.h>

int emitir_funcion(const char *nombre, int retorno, char *salida, int cap) {
    if (nombre == NULL || salida == NULL || cap <= 0) {
        return -1;
    }

    char linea_retorno[64];
    snprintf(linea_retorno, sizeof(linea_retorno), "movq $%d, %%rax\n", retorno);

    size_t largo_nombre = strlen(nombre);
    size_t total = 0;

    total += strlen(".text\n");
    total += strlen(".globl ") + largo_nombre + strlen("\n");
    total += largo_nombre + strlen(":\n");
    total += strlen("pushq %rbp\n");
    total += strlen("movq %rsp, %rbp\n");
    total += strlen(linea_retorno);
    total += strlen("leave\n");
    total += strlen("ret\n");

    if (total + 1 > (size_t)cap) {
        return -1;
    }

    salida[0] = '\0';
    strcat(salida, ".text\n");
    strcat(salida, ".globl ");
    strcat(salida, nombre);
    strcat(salida, "\n");
    strcat(salida, nombre);
    strcat(salida, ":\n");
    strcat(salida, "pushq %rbp\n");
    strcat(salida, "movq %rsp, %rbp\n");
    strcat(salida, linea_retorno);
    strcat(salida, "leave\n");
    strcat(salida, "ret\n");

    return 0;
}
