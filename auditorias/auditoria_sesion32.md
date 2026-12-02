# Bitácora de Requerimientos y Auditoría IA — Sesión 32
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Asignación Ingenua de Registros  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Oscar Mauricio Matos Quintana  
**Matrícula:** 24390862  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Asignador directo de temporales a registros  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> Es el asignador más simple: cada temporal vive en su propia ranura de 8 bytes de la pila y solo pasa por un registro mientras se opera con él (cargar, operar, guardar). `t0` queda en `-8(%rbp)`, `t1` en `-16(%rbp)` y así hacia abajo, por eso la fórmula es `-8 * (N + 1)` y no `-8 * N`: `0(%rbp)` es el `%rbp` guardado de quien llamó, y `8(%rbp)` es la dirección de regreso. Un temporal nunca puede dar 0 ni un número positivo.
>
> Leo el número a mano, dígito por dígito, sin `atoi` ni `strtol`, porque esas aceptan signos y espacios. Así, `t-2` o `t 3` no son nombres válidos. También reviso que `-8 * (N + 1)` quepa en un `int`: el desplazamiento de x86-64 es de 32 bits, y la presentación pone justo eso como punto de falla, funciones con miles de temporales.
>
> Los registros de trabajo están en una tabla fija: `%rax`, `%rbx`, `%r10` y `%r11`. Reviso el índice por los dos lados, también los negativos, antes de leer la tabla.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C11 compilado con `gcc -std=c11 -Wall -Wextra -Werror`, solo biblioteca estándar. El archivo se enlaza con un harness externo que ya tiene `main()`. Contrato en `api_sesion32.h`: `int slot_temporal(const char *temporal)` y `const char *registro_de_trabajo(int indice)`. |
| **Rol (R)** | Ingeniero de compiladores que escribe el asignador ingenuo de registros del backend x86-64. |
| **Especificación (E)** | Asignación ingenua: `slot_temporal` recibe `tN` y devuelve su desplazamiento en el marco, `-8 * (N + 1)`; un nombre que no sea `t` seguido de dígitos vale 0. `registro_de_trabajo` devuelve el registro AT&T del pool `%rax`, `%rbx`, `%r10`, `%r11` según el índice; fuera del pool devuelve `ninguno`. |
| **Output (O)** | Solo el código, sin `main()`, con su complejidad. |

### 2.2 Prompt Estructurado
```text
CONTEXTO: Programo en C11 y compilo con gcc -std=c11 -Wall -Wextra -Werror, así que
cualquier advertencia del compilador rompe la compilación. Solo puedo usar la
biblioteca estándar. Mi archivo se enlaza con un harness externo que ya tiene su
propio main(), por lo tanto mi código no debe declarar main().
El contrato está en api_sesion32.h y no lo puedo cambiar:

    int slot_temporal(const char *temporal);
    const char *registro_de_trabajo(int indice);

ROL: Actúa como ingeniero de compiladores que escribe el asignador ingenuo de
registros del backend x86-64.

ESPECIFICACIÓN:
1. slot_temporal recibe el nombre de un temporal tN (t0, t1, ...) y devuelve su
   desplazamiento en el marco de pila: cada temporal ocupa 8 bytes, así que el
   desplazamiento es -8 * (N + 1).
2. Un nombre que no sea t seguido de dígitos es inválido y vale 0.
3. registro_de_trabajo devuelve el nombre AT&T del registro de trabajo con ese
   índice. El pool es %rax, %rbx, %r10 y %r11, en ese orden. Del índice 4 en
   adelante no hay registro y devuelve "ninguno".

OUTPUT: Devuelve únicamente el bloque de código C con los #include necesarios y sin
main(), seguido de la complejidad de cada función.
```

---

## 3. Código Devuelto por el Modelo
Modelo consultado: Claude (Anthropic), 2 de diciembre de 2026, con el prompt de la sección 2.2.

```c
#include "api_sesion32.h"
#include <stdlib.h>

/* Registros de trabajo reservados para el patron load-op-store. */
static const char *registros[] = {"%rax", "%rbx", "%r10", "%r11"};
#define NUM_REGISTROS 4

/* Devuelve el desplazamiento en el marco de pila del temporal tN:
 * -8 * (N + 1). Si el nombre no es valido devuelve 0. */
int slot_temporal(const char *temporal) {
    if (temporal == NULL || temporal[0] != 't') {
        return 0;
    }

    char *fin;
    long n = strtol(temporal + 1, &fin, 10);
    if (fin == temporal + 1 || *fin != '\0') {
        return 0;  /* no hay digitos o sobra texto */
    }

    return (int)(-8 * (n + 1));
}

/* Devuelve el registro de trabajo para el indice dado, o "ninguno". */
const char *registro_de_trabajo(int indice) {
    if (indice >= NUM_REGISTROS) {
        return "ninguno";
    }
    return registros[indice];
}

/* Complejidad:
 * slot_temporal: O(k), con k el numero de digitos del nombre.
 * registro_de_trabajo: O(1). */
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Mapeo eficiente de registros RAX, RBX

### Salida del harness
Celda `gcc -std=c11 -Wall -Wextra -Werror harness_sesion32_c.c artesano_sesion32_c.c`:
```text
=== AUDITORIA SESION 32 - Asignador directo de temporales a registros ===
Caso                               esperado:              obtenido:              resultado
[ 1] slot_temporal("t0")                esperado: -8           obtenido: -8           OK
[ 2] slot_temporal("t7")                esperado: -64          obtenido: -64          OK
[ 3] slot_temporal("x")                 esperado: 0            obtenido: 0            OK
[ 4] registro_de_trabajo(0)             esperado: %rax         obtenido: %rax         OK
[ 5] registro_de_trabajo(3)             esperado: %r11         obtenido: %r11         OK
[ 6] registro_de_trabajo(4)             esperado: ninguno      obtenido: ninguno      OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion32.md
```

La celda con `ia_sesion32_c.c` dio exactamente la misma salida, línea por línea, y las dos compilaron sin advertencias.

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

Las casillas son de mi versión. La de la IA lee fuera del arreglo con `registro_de_trabajo(-1)`, como explico en el reporte.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> La IA cumplió los seis casos. También coincidimos en `t3x`, `_t0`, `T1` y `NULL`, que dieron 0, en `t01`, que dio -16 igual que `t1`, y en `registro_de_trabajo(100)`, que dio `ninguno`.
>
> La falla más grave de la IA son los signos. Lee el número con `strtol`, que acepta un `-` o un `+` y salta los espacios. Con `t-2` regresó 8 y con `t-3` regresó 16: desplazamientos positivos. `8(%rbp)` es la dirección de regreso, así que guardar ahí un temporal hace que la función regrese a cualquier lado. `t+3` y `t 3` le dieron -32, como si fueran `t3`. Mi versión lee solo dígitos y los rechaza.
>
> La segunda falla es con muchos temporales. La IA no revisa que `-8 * (N + 1)` quepa en un `int`: `t268435456` le dio 2147483640 y `t300000000` dio 1894967288, otra vez positivos. Es el tercer punto de falla de la diapositiva. Mi versión regresa 0 desde `t268435456`; `t268435455` sí cabe y las dos dieron -2147483648.
>
> La tercera está en `registro_de_trabajo`. La IA solo revisa `indice >= 4`, así que con -1 lee `registros[-1]`, fuera del arreglo. En mi corrida regresó `NULL` por casualidad, pero es comportamiento indefinido: puede regresar basura o tirar el programa. Mi versión también revisa `indice < 0`.
>
> El error que tenía yo estaba en el nombre `t` solo. Mi primera versión revisaba la `t` y luego recorría los dígitos, pero si no había ninguno, N se quedaba en 0 y `t` daba -8, la misma ranura que `t0`: dos temporales que se pisan, el primer punto de falla de la diapositiva. La IA revisa que `strtol` haya leído algo (`fin == temporal + 1`) y regresó 0. Agregué esa revisión.
>
> Algo que el contrato no ve: en la ABI de x86-64, `%rbx` lo tiene que conservar la función que lo usa. Si el código generado lo usa como registro de trabajo, el prólogo tiene que guardarlo y el epílogo restaurarlo (sesión 34); `%r10` y `%r11` no tienen ese problema. Y en el proyecto, los temporales se llaman `_t0`, así que con este contrato tal cual valdrían 0.

---
**Firma digital:** OscardMQ
