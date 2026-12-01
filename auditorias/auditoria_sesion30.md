# Bitácora de Requerimientos y Auditoría IA — Sesión 30
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Hito 3: Generador de TAC End-to-End  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Oscar Mauricio Matos Quintana  
**Matrícula:** 24390862  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Traductor completo de AST a TAC  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> Esta sesión junta la 22 (TAC en postorden con el "lugar" del resultado) y la 28 (plegado). La diferencia es que aquí el plegado pasa durante el recorrido, antes de emitir: si los dos hijos dan un literal, hago la cuenta y regreso el literal como lugar, sin escribir ninguna línea. Así, `(2 + 3) * (4 + 5)` no emite nada y el resultado es `45`.
>
> Las identidades son las de la sesión 28: `x + 0`, `0 + x`, `x - 0`, `x * 1`, `1 * x`, `x / 1`, `x * 0` y `0 * x`. La nueva complicación es `x * 0`. Cuando me doy cuenta de que el lado derecho es 0, ya escribí las líneas de `x`, y ya no sirven: serían temporales que nadie usa, justo lo que la sesión 29 y el Hito 3 dicen que no debe quedar. Como un lado literal no emite líneas, lo último que se escribió es lo de `x`, así que lo deshago: regreso el contador de líneas y el de temporales a como estaban antes de ese nodo.
>
> La división entre cero no se pliega, y sigue la revisión de la sesión 28 para que el resultado quepa en un `int`. Si algo falla (no hay espacio, un nodo no es válido o el resultado no cabe en `cap`), regreso -1 y borro lo que alcancé a escribir. No dejo TAC a medias.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C11 compilado con `gcc -std=c11 -Wall -Wextra -Werror`, solo biblioteca estándar. El archivo se enlaza con un harness externo que ya tiene `main()`. Contrato en `api_sesion30.h`: el `struct Nodo` (`tipo`, `op`, `valor[16]`, `izq`, `der`) e `int generar_tac_opt(const Nodo *raiz, char lineas[][64], int max, char *resultado, int cap)`. |
| **Rol (R)** | Ingeniero de compiladores que integra la generación de TAC con el plegado de constantes. |
| **Especificación (E)** | AST a TAC optimizado: postorden desde `lineas[0]` con temporales `_t0`, `_t1`...; devuelve cuántas líneas escribió y deja en `resultado` el literal, la variable o el temporal final; dos operandos literales se pliegan sin emitir línea (sin dividir entre cero ni salirse de `int`); identidades `x + 0`, `x * 1` y `x * 0` sin línea; árbol inválido, falta de espacio o resultado que no cabe: -1 y `resultado` vacío. |
| **Output (O)** | Solo el código, sin `main()`, con su complejidad. |

### 2.2 Prompt Estructurado
```text
CONTEXTO: Programo en C11 y compilo con gcc -std=c11 -Wall -Wextra -Werror, así que
cualquier advertencia del compilador rompe la compilación. Solo puedo usar la
biblioteca estándar. Mi archivo se enlaza con un harness externo que ya tiene su
propio main(), por lo tanto mi código no debe declarar main().
El contrato está en api_sesion30.h y no lo puedo cambiar:

    typedef struct Nodo {
        char tipo;
        char op;
        char valor[16];
        struct Nodo *izq;
        struct Nodo *der;
    } Nodo;
    int generar_tac_opt(const Nodo *raiz, char lineas[][64], int max,
                        char *resultado, int cap);

ROL: Actúa como ingeniero de compiladores que integra la generación de TAC con el
plegado de constantes.

ESPECIFICACIÓN:
1. generar_tac_opt traduce el árbol en postorden a TAC desde lineas[0], con
   temporales _t0, _t1..., y devuelve cuántas líneas escribió. En resultado
   escribe el lugar del valor final: un literal, una variable o un temporal.
2. Los nodos son 'N' (número en valor), 'V' (variable en valor) y 'B' (operador
   binario en op: +, -, * o /, con hijos izq y der).
3. Si los dos operandos de un 'B' son literales, calcula el resultado y no emite
   línea. No pliega una división entre cero ni un resultado que no cabe en un
   int.
4. Identidades: x + 0 y x * 1 dejan x como lugar; x * 0 deja 0. No generan
   línea.
5. Si el árbol no es válido, no hay lugar en lineas o el resultado no cabe en
   cap, devuelve -1 y deja resultado vacío.

OUTPUT: Devuelve únicamente el bloque de código C con los #include necesarios y sin
main(), seguido de la complejidad de cada función.
```

---

## 3. Código Devuelto por el Modelo
Modelo consultado: Claude (Anthropic), 1 de diciembre de 2026, con el prompt de la sección 2.2.

```c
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
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Suite de 5 programas complejos

### Salida del harness
Celda `gcc -std=c11 -Wall -Wextra -Werror harness_sesion30_c.c artesano_sesion30_c.c`:
```text
=== AUDITORIA SESION 30 - AST a TAC optimizado de punta a punta ===
Caso                               esperado:              obtenido:              resultado
[ 1] x + 2 * 3 (linea)                  esperado: _t0 = x + 6  obtenido: _t0 = x + 6  OK
[ 2] x + 2 * 3 (resultado)              esperado: _t0          obtenido: _t0          OK
[ 3] x * y + 2 * 3
     esperado: _t1 = _t0 + 6
     obtenido: _t1 = _t0 + 6
     -> OK
[ 4] todo constante: sin lineas         esperado: 0            obtenido: 0            OK
[ 5] todo constante: resultado          esperado: 45           obtenido: 45           OK
[ 6] x + 0 (identidad)                  esperado: x            obtenido: x            OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion30.md
```

La celda con `ia_sesion30_c.c` dio exactamente la misma salida, línea por línea, y las dos compilaron sin advertencias.

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> La IA cumplió los seis casos. Esta vez puse en el prompt la regla de la sesión 28 sobre no plegar lo que no cabe en un `int`, y la IA la respetó: ninguna de las dos plegó `2147483647 + 1`. También coincidimos en `6 / (3 - 3)`: el paréntesis se pliega a 0 y queda `_t0 = 6 / 0`, sin plegar. Coincidimos además en `-7 / 2`, que da `-3`; en `(x + 0) * 1`, que deja `x` sin ninguna línea; y en el operador `%`, que regresa -1.
>
> La primera falla de la IA está en `x * 0`. Pone 0 como lugar, pero la línea que ya había escrito para `x` se queda. En `(a * b) * 0 + c * d` escribió `_t0 = a * b` y `_t1 = c * d`, y `_t0` nunca se usa. El valor final es correcto, pero queda un temporal que nadie usa, y el Hito 3 pide justo lo contrario. Mi versión deshace esas líneas y solo deja `_t0 = c * d`.
>
> La segunda falla es con los errores. La IA regresa -1, pero deja las líneas que ya había escrito. Con `max = 1` para `a * b + c * d`, `l[0]` se quedó con `_t0 = a * b`. Con `cap = 3`, escribió las tres líneas completas y solo falló al copiar el resultado. Quien ignore el -1 ve un TAC que parece válido. Otra vez "mejor nada que algo cortado": mi versión las borra.
>
> El error que tenía yo estaba en los nodos `N`. Confiaba en que un nodo `N` siempre traía un número. Con el valor `1x`, mi primera versión emitió `_t0 = x + 1x`, y con un `-` solo regresó `-` como resultado. La IA revisa cada literal con `strtoll` y regresó -1. Agregué la revisión con la función `entero()` de la sesión 28.
>
> Hay algo que el contrato deja pasar. Por cómo funciona la regla `x * 0`, en `(a / b) * 0` la división también desaparecería, aunque `b` valga 0 en ejecución. En la sesión 28 no plegué `0 / x` justo por eso. Aquí lo dejé porque el contrato lo pide, pero es un caso en el que el programa optimizado no hace exactamente lo mismo que el original.

---
**Firma digital:** OscardMQ
