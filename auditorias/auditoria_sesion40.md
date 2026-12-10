# Bitácora de Requerimientos y Auditoría IA — Sesión 40
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Hito 4: Demostración Final del Compilador  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Oscar Mauricio Matos Quintana  
**Matrícula:** 24390862  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Compilador Modular Funcional Completo  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> Las funciones de apoyo ya venían en el archivo (`saltar`, `leer_nombre`, `evaluar` y las demás), así que solo escribí `ejecutar_programa`. Si `fuente` es `NULL` regreso 0. La tabla es un arreglo de 16 `Variable` con un contador `n`.
>
> En cada vuelta salto los espacios. Si llego al final sin `return`, regreso 0, y si encuentro un `;` suelto lo salto como sentencia vacía. Si la sentencia no empieza con letra regreso 0, porque está mal escrita. Si empieza con letra leo el nombre. Cuando el nombre es `return`, evalúo lo que sigue y regreso ese valor, así que lo que venga después ya no se lee.
>
> Si no es `return` debe seguir un `=`. Evalúo la expresión y busco el nombre en la tabla con `strcmp`. No usé `buscar`, porque regresa 0 tanto si la variable no existe como si vale 0. Si la encuentro le cambio el valor, y si no, la agrego, salvo que ya haya 16: en ese caso regreso 0 para no escribir fuera del arreglo. Al final reviso que después de la expresión venga un `;` o el final del texto. Si viene otra cosa, como en `x = 2 + 3 + 4`, regreso 0.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C11 compilado con `gcc -std=c11 -Wall -Wextra -Werror`, solo biblioteca estándar. El archivo se enlaza con un harness externo que ya tiene `main()`. Contrato en `api_sesion40.h`: `typedef struct { char nombre[16]; long valor; } Variable;` y `long ejecutar_programa(const char *fuente)`. |
| **Rol (R)** | Ingeniero de compiladores que integra el pipeline completo: del texto fuente al resultado. |
| **Especificación (E)** | Pipeline completo: `ejecutar_programa` recorre sentencias separadas por `;` (asignaciones `nombre = expresión` y `return expresión`), con a lo más un operador `+`, `-` o `*` por expresión y hasta 16 variables. Las variables sin asignar valen 0, el `return` termina el programa y sin `return`, con el programa vacío o con `NULL` regresa 0. |
| **Output (O)** | Solo el código, sin `main()`, con su complejidad. |

### 2.2 Prompt Estructurado
```text
CONTEXTO: Programo en C11 y compilo con gcc -std=c11 -Wall -Wextra -Werror, así que
cualquier advertencia del compilador rompe la compilación. Solo puedo usar la
biblioteca estándar. Mi archivo se enlaza con un harness externo que ya tiene su
propio main(), por lo tanto mi código no debe declarar main().
El contrato está en api_sesion40.h y no lo puedo cambiar:

    typedef struct { char nombre[16]; long valor; } Variable;
    long ejecutar_programa(const char *fuente);

ROL: Actúa como ingeniero de compiladores que integra el pipeline completo: del
texto fuente al resultado.

ESPECIFICACIÓN:
1. ejecutar_programa recibe un programa de un mini lenguaje con sentencias
   separadas por ';'. Cada sentencia es una asignación (nombre = expresión) o
   return expresión. Por ejemplo, "x = 2; y = x * 3; return y - 1" devuelve 5.
2. Una expresión es un átomo, o dos átomos con un solo operador entre ellos (+, -
   o *). Un átomo es un número entero o el nombre de una variable.
3. Las asignaciones se ejecutan en orden y la tabla de variables, de tipo
   Variable, guarda como máximo 16. Una variable que no se ha asignado vale 0.
4. El return devuelve el valor de su expresión y termina el programa. Si no hay
   return, si el programa está vacío o si fuente es NULL, devuelve 0.

OUTPUT: Devuelve únicamente el bloque de código C con los #include necesarios y sin
main(), seguido de la complejidad de cada función. Contesta directo, sin usar
herramientas ni archivos.
```

---

## 3. Código Devuelto por el Modelo
Modelo consultado: Claude (Anthropic), 10 de diciembre de 2026, con el prompt de la sección 2.2, en una consulta aparte que no tenía el harness ni la versión de la Fase 1. El código va tal como lo devolvió. Reportó tiempo O(n · V) con V ≤ 16, es decir O(n), donde n es la longitud del programa, y espacio O(1).

```c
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
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Seis programas representativos (la batería de 10 va en el proyecto)

### Salida del harness
Celda `gcc -std=c11 -Wall -Wextra -Werror harness_sesion40_c.c artesano_sesion40_c.c`:
```text
=== AUDITORIA SESION 40 - Compilador Modular Funcional Completo ===
Caso                               esperado:              obtenido:              resultado
[ 1] x = 5; return x + 3                esperado: 8            obtenido: 8            OK
[ 2] x = 2; y = x * 3; return y - 1     esperado: 5            obtenido: 5            OK
[ 3] a = 4; b = a * a; return b         esperado: 16           obtenido: 16           OK
[ 4] return 7                           esperado: 7            obtenido: 7            OK
[ 5] x = 0; return x                    esperado: 0            obtenido: 0            OK
[ 6] return z                           esperado: 0            obtenido: 0            OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion40.md
```

La celda con `ia_sesion40_c.c` dio exactamente la misma salida, línea por línea, y las dos compilaron sin advertencias.

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> La IA cumplió los seis casos. Como su archivo no tiene las funciones de apoyo del laboratorio, escribió las suyas: guarda el texto y la tabla en un `struct Estado` y tiene funciones para el nombre, el átomo y la expresión. Hace la aritmética en `unsigned long` para que un desbordamiento no sea comportamiento indefinido.
>
> Se corrió un programa extra con las dos versiones. Dieron lo mismo en la reasignación (`x = 1; x = x + 1; return x` da 2), en lo que sigue a un `return`, en el programa sin `return`, vacío o con `NULL`, sin espacios (`x=5;return x+3`), con saltos de línea, con sentencias vacías, con nombres como `x1`, `_t` y `returnx`, con exactamente 16 variables y en las sentencias mal escritas (`5 = x`, `x = 5 return x`, `x == 5`, `x = 2 + 3 + 4`).
>
> Hubo tres diferencias:
>
> - **Números negativos.** El contrato dice que un átomo es un número entero, sin aclarar el signo. La función `leer_atomo` del laboratorio acepta `-3`, y la IA no: `return -3` da -3 en la Fase 1 y 0 en la IA, y `x = -2; return x * x` da 4 y 0. La IA lo dijo en su respuesta y propone escribir `0 - 3`.
> - **Lo que sigue al return.** La Fase 1 no revisa qué viene después de la expresión del `return`. Por eso `return 2 + 3 + 4` da 5 y `y = 12; return y / 2` da 12, aunque `/` no es un operador del lenguaje. En las asignaciones sí lo revisa. La IA lo revisa en los dos lugares y regresa 0. Este caso lo omitió la Fase 1.
> - **La variable 17.** Con la tabla llena, la Fase 1 regresa 0 y la IA ignora esa asignación y sigue. Con 17 variables y `return a`, la Fase 1 da 0 y la IA da 1. Ninguna de las dos escribe fuera del arreglo: el programa extra se compiló con `-fsanitize=undefined`, que revisa los límites de los arreglos, y no se detuvo.
>
> Hay un caso que ninguna de las dos cubre: los nombres de más de 15 letras se cortan para caber en `nombre[16]`. Con `variable_muy_larga_1 = 1; variable_muy_larga_2 = 2; return variable_muy_larga_1` las dos regresan 2, porque las dos variables quedan como `variable_muy_la`. En la Fase 1 ese corte lo hace `leer_nombre`, que ya venía en el laboratorio, y el tamaño lo fija el contrato.
>
> Las dos versiones compilan también con `-O2 -Wconversion -Wshadow` sin advertencias.

---
**Firma digital:** OscardMQ
