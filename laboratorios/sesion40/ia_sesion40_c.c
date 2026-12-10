/* ia_sesion40_c.c - Fase 2: El Cientifico
 *
 * Pega aqui el codigo que te devolvio la IA, con la MISMA firma
 * que declara api_sesion40.h. No puede traer main().
 */
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include "api_sesion40.h"

#define MAX_VARS 16

typedef struct {
    const char *p;
    Variable vars[MAX_VARS];
    int n;
} Estado;

static void blancos(Estado *e)
{
    while (isspace((unsigned char)*e->p)) e->p++;
}

/* Lee un identificador; si pasa de 15 caracteres se trunca para caber en nombre[16]. */
static int leer_nombre(Estado *e, char nombre[16])
{
    size_t len = 0;
    blancos(e);
    if (!isalpha((unsigned char)*e->p) && *e->p != '_') return 0;
    while (isalnum((unsigned char)*e->p) || *e->p == '_') {
        if (len < 15) nombre[len++] = *e->p;
        e->p++;
    }
    nombre[len] = '\0';
    return 1;
}

static Variable *buscar(Estado *e, const char *nombre)
{
    for (int i = 0; i < e->n; i++)
        if (strcmp(e->vars[i].nombre, nombre) == 0) return &e->vars[i];
    return NULL;
}

static int atomo(Estado *e, long *v)
{
    char nombre[16];
    blancos(e);
    if (isdigit((unsigned char)*e->p)) {
        char *fin;
        *v = strtol(e->p, &fin, 10);
        e->p = fin;
        return 1;
    }
    if (!leer_nombre(e, nombre)) return 0;
    Variable *var = buscar(e, nombre);
    *v = var ? var->valor : 0;          /* sin asignar vale 0 */
    return 1;
}

static int expresion(Estado *e, long *v)
{
    long a, b;
    if (!atomo(e, &a)) return 0;
    blancos(e);
    char op = *e->p;
    if (op != '+' && op != '-' && op != '*') { *v = a; return 1; }
    e->p++;
    if (!atomo(e, &b)) return 0;
    /* aritmética en unsigned: el desbordamiento da vuelta en vez de ser UB */
    unsigned long ua = (unsigned long)a, ub = (unsigned long)b;
    *v = (long)(op == '+' ? ua + ub : op == '-' ? ua - ub : ua * ub);
    return 1;
}

static int fin_sentencia(Estado *e)
{
    blancos(e);
    return *e->p == ';' || *e->p == '\0';
}

long ejecutar_programa(const char *fuente)
{
    if (fuente == NULL) return 0;
    Estado e = { .p = fuente, .n = 0 };

    for (;;) {
        char nombre[16];
        long v;

        blancos(&e);
        if (*e.p == '\0') return 0;                 /* sin return */
        if (*e.p == ';') { e.p++; continue; }       /* sentencia vacía */
        if (!leer_nombre(&e, nombre)) return 0;

        if (strcmp(nombre, "return") == 0)
            return (expresion(&e, &v) && fin_sentencia(&e)) ? v : 0;

        blancos(&e);
        if (*e.p != '=') return 0;
        e.p++;
        if (!expresion(&e, &v) || !fin_sentencia(&e)) return 0;

        Variable *var = buscar(&e, nombre);
        if (var == NULL && e.n < MAX_VARS) {
            var = &e.vars[e.n++];
            strcpy(var->nombre, nombre);
        }
        if (var != NULL) var->valor = v;  /* ponytail: si la tabla está llena, la variable 17 se ignora */
    }
}
