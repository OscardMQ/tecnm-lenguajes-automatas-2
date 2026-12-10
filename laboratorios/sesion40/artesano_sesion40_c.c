/* artesano_sesion40_c.c - Fase 1: El Artesano (sin IA)
 * Compilador Modular Funcional Completo.
 *
 * Implementa lo que declara api_sesion40.h.
 * El harness compila este archivo junto con el suyo: no escribas main().
 */
#include "api_sesion40.h"
#include <stdio.h>
#include <string.h>

#include <ctype.h>

/* Estos ayudantes ya estan resueltos: usalos tal cual. */
const char *saltar(const char *p) {
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
    return p;
}

int es_letra(char c) {
    return isalpha((unsigned char)c) || c == '_';
}

int es_alnum(char c) {
    return isalnum((unsigned char)c) || c == '_';
}

const char *leer_nombre(const char *p, char *destino, int cap) {
    int len = 0;
    while (es_alnum(*p)) {
        if (len < cap - 1) destino[len++] = *p;
        p++;
    }
    destino[len] = '\0';
    return p;
}

long buscar(const Variable *vars, int n, const char *nombre) {
    for (int i = 0; i < n; i++) {
        if (strcmp(vars[i].nombre, nombre) == 0) return vars[i].valor;
    }
    return 0;
}

const char *leer_atomo(const char *p, const Variable *vars, int n, long *valor) {
    p = saltar(p);
    int signo = 1;
    if (*p == '+' || *p == '-') {
        if (*p == '-') signo = -1;
        p++;
        p = saltar(p);
    }
    if (*p >= '0' && *p <= '9') {
        long v = 0;
        while (*p >= '0' && *p <= '9') {
            v = v * 10 + (*p - '0');
            p++;
        }
        *valor = signo * v;
        return p;
    }
    if (es_letra(*p)) {
        char nombre[16];
        p = leer_nombre(p, nombre, 16);
        *valor = signo * buscar(vars, n, nombre);
        return p;
    }
    *valor = 0;
    return p;
}

long evaluar(const char *p, const Variable *vars, int n, const char **fin) {
    long a = 0;
    long b = 0;
    p = leer_atomo(p, vars, n, &a);
    p = saltar(p);
    if (*p == '+' || *p == '-' || *p == '*') {
        char op = *p;
        p++;
        p = leer_atomo(p, vars, n, &b);
        if (op == '+') a += b;
        else if (op == '-') a -= b;
        else a *= b;
    }
    *fin = p;
    return a;
}

long ejecutar_programa(const char *fuente) {
    if (fuente == NULL) {
        return 0;
    }

    Variable vars[16];
    int n = 0;
    const char *p = fuente;

    while (*p != '\0') {
        p = saltar(p);

        if (*p == '\0') {
            return 0;
        }

        if (*p == ';') {
            p++;
            continue;
        }

        if (!es_letra(*p)) {
            return 0;
        }

        char nombre[16];
        p = leer_nombre(p, nombre, 16);

        if (strcmp(nombre, "return") == 0) {
            const char *fin = NULL;
            long resultado = evaluar(p, vars, n, &fin);
            return resultado;
        }

        p = saltar(p);
        if (*p != '=') {
            return 0;
        }
        p++;

        const char *fin = NULL;
        long valor = evaluar(p, vars, n, &fin);

        int pos = -1;
        for (int i = 0; i < n; i++) {
            if (strcmp(vars[i].nombre, nombre) == 0) {
                pos = i;
                break;
            }
        }

        if (pos != -1) {
            vars[pos].valor = valor;
        } else {
            if (n >= 16) {
                return 0;
            }
            strcpy(vars[n].nombre, nombre);
            vars[n].valor = valor;
            n++;
        }

        p = saltar(fin);
        if (*p == ';') {
            p++;
        } else if (*p != '\0') {
            return 0;
        }
    }

    return 0;
}
