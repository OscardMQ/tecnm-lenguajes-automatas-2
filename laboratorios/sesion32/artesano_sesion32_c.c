/* artesano_sesion32_c.c - Fase 1: El Artesano (sin IA)
 * Asignador directo de temporales a registros.
 *
 * Implementa lo que declara api_sesion32.h.
 * El harness compila este archivo junto con el suyo: no escribas main().
 */
#include "api_sesion32.h"
#include <ctype.h>
#include <limits.h>
#include <stddef.h>

/* tN -> -8 * (N + 1). Las ranuras crecen hacia abajo desde %rbp: t0 es -8(%rbp),
 * t1 es -16(%rbp)... 0(%rbp) es el %rbp guardado y 8(%rbp) la direccion de
 * regreso, asi que un temporal nunca puede dar 0 ni un desplazamiento positivo. */
int slot_temporal(const char *temporal) {
    if (temporal == NULL || temporal[0] != 't') return 0;
    const char *p = temporal + 1;
    if (*p == '\0') return 0;   /* agregado en la auditoria: "t" sin numero no es t0 */

    long long n = 0;
    for (; *p != '\0'; p++) {
        if (!isdigit((unsigned char)*p)) return 0;   /* sin signos, espacios ni texto sobrante */
        n = n * 10 + (*p - '0');
        if (n > INT_MAX / 8) return 0;   /* -8 * (n + 1) ya no cabe en un desplazamiento de 32 bits */
    }
    return (int)(-8 * (n + 1));
}

/* Pool fijo de registros de trabajo, en el orden del contrato. */
static const char *const POOL[] = {"%rax", "%rbx", "%r10", "%r11"};

const char *registro_de_trabajo(int indice) {
    if (indice < 0 || indice >= (int)(sizeof POOL / sizeof POOL[0])) return "ninguno";
    return POOL[indice];
}
