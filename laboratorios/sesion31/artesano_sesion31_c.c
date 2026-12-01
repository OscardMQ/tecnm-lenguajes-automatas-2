/* artesano_sesion31_c.c - Fase 1: El Artesano (sin IA)
 * Mapeo de TAC a instrucciones mov/add/sub.
 *
 * Implementa lo que declara api_sesion31.h.
 * El harness compila este archivo junto con el suyo: no escribas main().
 */
#include "api_sesion31.h"
#include <ctype.h>
#include <errno.h>
#include <stdint.h>
#include <stdlib.h>

/* Mnemonicos AT&T de 64 bits (sufijo q). La division no entra: idivq no es
 * "origen, destino" como addq; divide RDX:RAX y antes hay que extender el signo con cqto. */
const char *mnemonico(char op) {
    switch (op) {
    case '+': return "addq";
    case '-': return "subq";
    case '*': return "imulq";
    default:  return "nop";
    }
}

static const char *espacios(const char *p) {
    while (*p == ' ') p++;
    return p;
}

/* Literal decimal con '-' opcional, leido en 64 bits. Avanza *p si lo pudo leer. */
static int literal(const char **p, long long *v) {
    const char *s = *p;
    const char *d = (*s == '-') ? s + 1 : s;
    if (!isdigit((unsigned char)*d)) return 0;       /* "-" solo, "+5" o nada no son numeros */
    char *fin;
    errno = 0;
    *v = strtoll(s, &fin, 10);
    if (errno == ERANGE) return 0;                   /* no cabe ni en 64 bits */
    *p = fin;
    return 1;
}

/* "tN = A op B" -> el valor que deja la CPU. Mal formado: 0. */
long ejecutar_tac(const char *tac) {
    if (tac == NULL) return 0;

    const char *p = espacios(tac);
    /* agregado en la auditoria: el destino es un nombre (t3, _t3, x), no solo t y digitos */
    if (!isalpha((unsigned char)*p) && *p != '_') return 0;
    while (isalnum((unsigned char)*p) || *p == '_') p++;

    p = espacios(p);
    if (*p != '=') return 0;
    p = espacios(p + 1);

    long long a, b;
    if (!literal(&p, &a)) return 0;
    p = espacios(p);
    char op = *p;
    if (op != '+' && op != '-' && op != '*') return 0;   /* solo las tres del contrato */
    p = espacios(p + 1);
    if (!literal(&p, &b)) return 0;
    if (*espacios(p) != '\0') return 0;              /* nada de texto sobrante */

    /* Como la CPU: addq, subq e imulq dejan los 64 bits bajos y dan la vuelta al
     * desbordarse. En C eso con signo es comportamiento indefinido, asi que lo hago sin signo. */
    uint64_t x = (uint64_t)a, y = (uint64_t)b, r;
    if (op == '+') r = x + y;
    else if (op == '-') r = x - y;
    else r = x * y;
    return (long)(int64_t)r;
}
