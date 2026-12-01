/* artesano_sesion30_c.c - Fase 1: El Artesano (sin IA)
 * AST a TAC optimizado de punta a punta.
 *
 * Implementa lo que declara api_sesion30.h.
 * El harness compila este archivo junto con el suyo: no escribas main().
 */
#include "api_sesion30.h"
#include <limits.h>
#include <stdio.h>
#include <string.h>

/* Lo que llevo del recorrido: lineas escritas y temporales usados. */
typedef struct {
    char (*lineas)[64];
    int max, n, t;
} Gen;

/* Entero completo, como en la sesion 28: '-' opcional, al menos un digito y que quepa en int. */
static int entero(const char *s, long long *v) {
    const char *p = s;
    int neg = (*p == '-');
    if (neg) p++;
    if (*p == '\0' || strlen(p) > 10) return 0;
    long long x = 0;
    for (; *p; p++) {
        if (*p < '0' || *p > '9') return 0;
        x = x * 10 + (*p - '0');
    }
    x = neg ? -x : x;
    if (x < INT_MIN || x > INT_MAX) return 0;
    *v = x;
    return 1;
}

/* Solo pliega si el resultado cabe en un int y nunca divide entre cero. */
static int calcular(char o, long long x, long long y, long long *r) {
    switch (o) {
    case '+': *r = x + y; break;
    case '-': *r = x - y; break;
    case '*': *r = x * y; break;
    case '/':
        if (y == 0) return 0;                        /* la division entre cero llega tal cual al backend */
        *r = x / y;
        break;
    default: return 0;
    }
    return *r >= INT_MIN && *r <= INT_MAX;
}

/* x * 0 no necesita lo que se emitio para x: lo borro y regreso los temporales. */
static void deshacer(Gen *g, int n0, int t0) {
    for (int i = n0; i < g->n; i++) g->lineas[i][0] = '\0';
    g->n = n0;
    g->t = t0;
}

/* Postorden: primero los hijos, luego el nodo. Deja en lugar el literal, la variable
 * o el temporal con el resultado. Regresa 0 si algo sale mal. */
static int generar(Gen *g, const Nodo *nd, char lugar[16]) {
    if (nd == NULL) return 0;
    if (nd->tipo == 'N' || nd->tipo == 'V') {
        if (memchr(nd->valor, '\0', sizeof nd->valor) == NULL || nd->valor[0] == '\0') return 0;
        long long v;
        if (nd->tipo == 'N' && !entero(nd->valor, &v)) return 0;   /* agregado en la auditoria: "1x" o "-" no son numeros */
        memcpy(lugar, nd->valor, sizeof nd->valor);
        return 1;
    }
    if (nd->tipo != 'B' || nd->op == '\0' || strchr("+-*/", nd->op) == NULL) return 0;

    int n0 = g->n, t0 = g->t;
    char a[16], b[16];
    if (!generar(g, nd->izq, a) || !generar(g, nd->der, b)) return 0;

    long long x = 0, y = 0, r = 0;
    int ca = entero(a, &x), cb = entero(b, &y);
    char o = nd->op;

    /* 1) los dos lados constantes: un literal y ninguna linea */
    if (ca && cb && calcular(o, x, y, &r)) {
        snprintf(lugar, 16, "%lld", r);
        return 1;
    }

    /* 2) identidades. Un lado literal no emitio lineas, asi que lo ultimo
     *    que se escribio es del otro lado. */
    const char *queda = NULL;
    if ((o == '+' || o == '-') && cb && y == 0) queda = a;          /* x + 0, x - 0 */
    else if (o == '+' && ca && x == 0) queda = b;                   /* 0 + x */
    else if ((o == '*' || o == '/') && cb && y == 1) queda = a;     /* x * 1, x / 1 */
    else if (o == '*' && ca && x == 1) queda = b;                   /* 1 * x */
    else if (o == '*' && ((cb && y == 0) || (ca && x == 0))) {      /* x * 0, 0 * x */
        deshacer(g, n0, t0);
        queda = "0";
    }
    if (queda != NULL) {
        snprintf(lugar, 16, "%s", queda);
        return 1;
    }

    /* 3) no se puede simplificar: un temporal nuevo */
    if (g->n >= g->max) return 0;
    snprintf(lugar, 16, "_t%d", g->t);
    snprintf(g->lineas[g->n], 64, "%s = %s %c %s", lugar, a, o, b);   /* 15 + 15 + 15 + 6 < 64 */
    g->n++;
    g->t++;
    return 1;
}

/* Regresa cuantas lineas escribio, o -1 si algo sale mal. Si falla, no deja TAC a medias. */
int generar_tac_opt(const Nodo *raiz, char lineas[][64], int max, char *resultado, int cap) {
    if (resultado != NULL && cap > 0) resultado[0] = '\0';
    if (raiz == NULL || lineas == NULL || resultado == NULL || cap <= 0 || max < 0) return -1;

    Gen g = { lineas, max, 0, 0 };
    char lugar[16];
    if (!generar(&g, raiz, lugar) || strlen(lugar) >= (size_t)cap) {
        deshacer(&g, 0, 0);
        return -1;
    }
    memcpy(resultado, lugar, strlen(lugar) + 1);
    return g.n;
}
