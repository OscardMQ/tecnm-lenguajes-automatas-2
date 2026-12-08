# Bitácora de Requerimientos y Auditoría IA — Sesión 36
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Traducción de Comparaciones y Saltos  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Oscar Mauricio Matos Quintana  
**Matrícula:** 24390862  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Instrucciones cmp, jmp y saltos condicionales  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> El operador llega como texto, y en C `operador == "<"` compara direcciones de memoria, no el contenido. Por eso las dos funciones comparan con `strcmp`, que regresa 0 cuando los textos son iguales. Antes de eso revisan si `operador` es `NULL`, porque `strcmp` con `NULL` es comportamiento indefinido y el programa puede tronar.
>
> `salto_para` tiene un `if` por operador. En `<`, `<=`, `>` y `>=` el salto depende de `con_signo`: `jl`, `jle`, `jg` y `jge` con signo, y `jb`, `jbe`, `ja` y `jae` sin signo. En `==` y `!=` no cambia, porque dos números son iguales o no sin importar cómo se lean sus bits. Si el operador no es ninguno de los seis, regresa `nop`.
>
> `evaluar_salto` tiene la misma forma y regresa directo la comparación, que en C ya vale 1 o 0. Con un operador desconocido regresa 0.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C11 compilado con `gcc -std=c11 -Wall -Wextra -Werror`, solo biblioteca estándar. El archivo se enlaza con un harness externo que ya tiene `main()`. Contrato en `api_sesion36.h`: `const char *salto_para(const char *operador, int con_signo)` e `int evaluar_salto(const char *operador, long a, long b)`. |
| **Rol (R)** | Ingeniero de compiladores que traduce comparaciones y saltos del código intermedio a ensamblador x86-64. |
| **Especificación (E)** | Comparaciones y saltos: `salto_para` devuelve el salto condicional que se toma cuando la comparación es verdadera (`jl`, `jle`, `jg`, `jge` con signo; `jb`, `jbe`, `ja`, `jae` sin signo; `je` y `jne` en los dos casos) y `nop` si el operador no existe; `evaluar_salto` devuelve 1 si la comparación de `a` con `b` es verdadera y 0 si no, o si el operador no existe. |
| **Output (O)** | Solo el código, sin `main()`, con su complejidad. |

### 2.2 Prompt Estructurado
```text
CONTEXTO: Programo en C11 y compilo con gcc -std=c11 -Wall -Wextra -Werror, así que
cualquier advertencia del compilador rompe la compilación. Solo puedo usar la
biblioteca estándar. Mi archivo se enlaza con un harness externo que ya tiene su
propio main(), por lo tanto mi código no debe declarar main().
El contrato está en api_sesion36.h y no lo puedo cambiar:

    const char *salto_para(const char *operador, int con_signo);
    int evaluar_salto(const char *operador, long a, long b);

ROL: Actúa como ingeniero de compiladores que traduce comparaciones y saltos del
código intermedio a ensamblador x86-64.

ESPECIFICACIÓN:
1. salto_para recibe un operador relacional como texto (<, <=, >, >=, == o !=) y
   devuelve el nombre del salto condicional que se toma cuando la comparación es
   verdadera.
2. Si con_signo es distinto de 0 se usan jl, jle, jg y jge. Si es 0 se usan jb,
   jbe, ja y jae. Para == y != se usan je y jne en los dos casos.
3. Un operador desconocido devuelve "nop".
4. evaluar_salto devuelve 1 si la comparación de a con b es verdadera y 0 si no,
   igual que lo dirían las banderas de cmp. Un operador desconocido devuelve 0.

OUTPUT: Devuelve únicamente el bloque de código C con los #include necesarios y sin
main(), seguido de la complejidad de cada función. Contesta directo, sin usar
herramientas ni archivos.
```

---

## 3. Código Devuelto por el Modelo
Modelo consultado: Claude (Anthropic), 6 de diciembre de 2026, con el prompt de la sección 2.2, en una consulta aparte que no tenía el harness ni la versión de la Fase 1. El código va tal como lo devolvió. Para las dos funciones reportó complejidad O(1) en tiempo y en espacio.

```c
#include <string.h>
#include "api_sesion36.h"

const char *salto_para(const char *operador, int con_signo)
{
    if (operador == NULL) return "nop";

    if (strcmp(operador, "<") == 0)  return con_signo ? "jl"  : "jb";
    if (strcmp(operador, "<=") == 0) return con_signo ? "jle" : "jbe";
    if (strcmp(operador, ">") == 0)  return con_signo ? "jg"  : "ja";
    if (strcmp(operador, ">=") == 0) return con_signo ? "jge" : "jae";
    if (strcmp(operador, "==") == 0) return "je";
    if (strcmp(operador, "!=") == 0) return "jne";

    return "nop";
}

/* Comparación con signo, porque a y b son long. Se comparan directo y no con
   a - b: la resta puede desbordar, y en C eso es comportamiento indefinido.
   El resultado coincide con las banderas de cmp (por ejemplo, jl: SF != OF). */
int evaluar_salto(const char *operador, long a, long b)
{
    if (operador == NULL) return 0;

    if (strcmp(operador, "<") == 0)  return a < b;
    if (strcmp(operador, "<=") == 0) return a <= b;
    if (strcmp(operador, ">") == 0)  return a > b;
    if (strcmp(operador, ">=") == 0) return a >= b;
    if (strcmp(operador, "==") == 0) return a == b;
    if (strcmp(operador, "!=") == 0) return a != b;

    return 0;
}
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Estructuras if y ciclos en ensamblador

### Salida del harness
Celda `gcc -std=c11 -Wall -Wextra -Werror harness_sesion36_c.c artesano_sesion36_c.c`:
```text
=== AUDITORIA SESION 36 - Instrucciones cmp, jmp y saltos condicionales ===
Caso                               esperado:              obtenido:              resultado
[ 1] salto_para("<", 1)                 esperado: jl           obtenido: jl           OK
[ 2] salto_para("<", 0)                 esperado: jb           obtenido: jb           OK
[ 3] salto_para("==", 0)                esperado: je           obtenido: je           OK
[ 4] evaluar_salto("<", 3, 5)           esperado: 1            obtenido: 1            OK
[ 5] evaluar_salto(">=", 5, 5)          esperado: 1            obtenido: 1            OK
[ 6] evaluar_salto("!=", 7, 7)          esperado: 0            obtenido: 0            OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion36.md
```

La celda con `ia_sesion36_c.c` dio exactamente la misma salida, línea por línea, y las dos compilaron sin advertencias.

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> En esta sesión la IA no omitió ningún caso de los que se probaron. Su versión tiene la misma lógica que la de la Fase 1: un `strcmp` por operador, la revisión de `NULL` al principio y el valor por defecto al final. La especificación es una tabla cerrada de seis operadores, así que hay poco margen para resolverlo distinto. El prompt no mencionaba `NULL`, y aun así lo revisó.
>
> El harness solo prueba tres de las doce combinaciones de `salto_para` y tres operadores de `evaluar_salto`. Por eso se corrió un programa extra con las dos versiones, y la salida fue idéntica línea por línea:
>
> - Las doce combinaciones de operador y signo dieron el salto correcto. Con `con_signo` igual a 2 o a -1, `<` también dio `jl`, porque cualquier valor distinto de 0 cuenta como verdadero.
> - Los seis operadores con `(3, 5)`, `(5, 5)`, `(-1, 1)`, `(LONG_MIN, 1)` y `(LONG_MAX, -1)` dieron lo esperado. Los dos últimos son los que fallarían si se comparara con el signo de `a - b`, porque esa resta se desborda. Las dos versiones comparan directo, y la IA lo explica en su comentario.
> - Los textos que no son operadores (`""`, `=`, `<>`, `=<`, `<==`, `!` y `<` con un espacio antes o después) dieron `nop` y 0, igual que `NULL`.
>
> Las dos compilan también con `-O2 -Wconversion -Wshadow`, y no hubo nada que corregir.
>
> Hay cosas que el contrato no ve y que le tocan a quien genera el código:
>
> - `evaluar_salto` no recibe `con_signo`, así que siempre compara con signo. `("<", -1, 1)` da 1, que es lo que haría `jl`. Con `jb` el salto no se tomaría, porque los bits de -1 leídos sin signo son el número más grande. Es el primer punto de falla de la diapositiva.
> - El orden de `cmp` en sintaxis AT&T va al revés de como se lee: `cmpq %rbx, %rax` calcula `%rax - %rbx`. Para `a < b` con `jl`, `b` va primero. Si se invierten, `<` se comporta como `>`, aunque la tabla esté bien (segundo punto de falla).
> - `salto_para` regresa el salto que se toma cuando la comparación es verdadera. Para un `IFFALSE` hace falta el contrario. En el ejemplo del proyecto, `x < 3` se traduce a `cmpl $3, %eax` y `jge L1`.

---
**Firma digital:** OscardMQ
