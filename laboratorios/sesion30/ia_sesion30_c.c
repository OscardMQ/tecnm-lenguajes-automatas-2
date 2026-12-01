/* ia_sesion30_c.c - Fase 2: El Cientifico
 *
 * Pega aqui el codigo que te devolvio la IA, con la MISMA firma
 * que declara api_sesion30.h. No puede traer main().
 */
#include "api_sesion30.h"
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char (*lineas)[64];
    int max;
    int usadas;
    int siguiente_temporal;
    int error;
} Contexto;

/* Devuelve 1 si s es un literal entero completo que cabe en un int. */
static int literal_entero(const char *s, long long *valor) {
    if (s == NULL || *s == '\0') return 0;
    char *fin = NULL;
    errno = 0;
    long long v = strtoll(s, &fin, 10);
    if (errno == ERANGE || fin == s || *fin != '\0') return 0;
    if (v < INT_MIN || v > INT_MAX) return 0;
    *valor = v;
    return 1;
}

/* Emite "destino = a op b" con un temporal nuevo. */
static void emitir(Contexto *ctx, char destino[16], const char *a, char op, const char *b) {
    if (ctx->usadas >= ctx->max) {
        ctx->error = 1;
        return;
    }
    snprintf(destino, 16, "_t%d", ctx->siguiente_temporal++);
    snprintf(ctx->lineas[ctx->usadas++], 64, "%s = %s %c %s", destino, a, op, b);
}

/* Traduce el subarbol y deja en lugar el literal, la variable o el temporal. */
static void traducir(Contexto *ctx, const Nodo *nodo, char lugar[16]) {
    lugar[0] = '\0';
    if (ctx->error) return;
    if (nodo == NULL) {
        ctx->error = 1;
        return;
    }
    if (nodo->tipo == 'N') {
        long long v;
        if (!literal_entero(nodo->valor, &v)) {
            ctx->error = 1;
            return;
        }
        snprintf(lugar, 16, "%lld", v);
        return;
    }
    if (nodo->tipo == 'V') {
        if (nodo->valor[0] == '\0') {
            ctx->error = 1;
            return;
        }
        snprintf(lugar, 16, "%.15s", nodo->valor);
        return;
    }
    if (nodo->tipo != 'B' || nodo->op == '\0' || strchr("+-*/", nodo->op) == NULL) {
        ctx->error = 1;
        return;
    }

    char izq[16], der[16];
    traducir(ctx, nodo->izq, izq);
    traducir(ctx, nodo->der, der);
    if (ctx->error) return;

    long long a = 0, b = 0;
    int a_const = literal_entero(izq, &a);
    int b_const = literal_entero(der, &b);

    /* Plegado de constantes: sin dividir entre cero y sin salirse de int. */
    if (a_const && b_const) {
        long long r = 0;
        int plegable = 1;
        switch (nodo->op) {
            case '+': r = a + b; break;
            case '-': r = a - b; break;
            case '*': r = a * b; break;
            case '/':
                if (b == 0) plegable = 0;
                else r = a / b;
                break;
            default: plegable = 0; break;
        }
        if (plegable && r >= INT_MIN && r <= INT_MAX) {
            snprintf(lugar, 16, "%lld", r);
            return;
        }
    }

    /* Identidades algebraicas. */
    if (nodo->op == '+' && b_const && b == 0) { snprintf(lugar, 16, "%s", izq); return; }
    if (nodo->op == '+' && a_const && a == 0) { snprintf(lugar, 16, "%s", der); return; }
    if (nodo->op == '*' && b_const && b == 1) { snprintf(lugar, 16, "%s", izq); return; }
    if (nodo->op == '*' && a_const && a == 1) { snprintf(lugar, 16, "%s", der); return; }
    if (nodo->op == '*' && ((b_const && b == 0) || (a_const && a == 0))) {
        snprintf(lugar, 16, "0");
        return;
    }

    emitir(ctx, lugar, izq, nodo->op, der);
}

int generar_tac_opt(const Nodo *raiz, char lineas[][64], int max, char *resultado, int cap) {
    if (resultado == NULL || cap <= 0) return -1;
    resultado[0] = '\0';
    if (raiz == NULL || lineas == NULL || max < 0) return -1;

    Contexto ctx = { lineas, max, 0, 0, 0 };
    char lugar[16];
    traducir(&ctx, raiz, lugar);
    if (ctx.error) return -1;
    if ((int)strlen(lugar) >= cap) return -1;

    snprintf(resultado, (size_t)cap, "%s", lugar);
    return ctx.usadas;
}
