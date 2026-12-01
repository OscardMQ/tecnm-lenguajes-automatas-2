# Bitácora de Requerimientos y Auditoría IA — Sesión 31
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Introducción a Ensamblador x86-64  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Oscar Mauricio Matos Quintana  
**Matrícula:** 24390862  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Mapeo de TAC a instrucciones mov/add/sub  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> Es la primera pieza del backend: pasar cada operador del TAC a una instrucción de x86-64. En la sintaxis AT&T primero va el origen y después el destino, con `%` para los registros y `$` para los literales. `addq %rbx, %rax` calcula `rax = rax + rbx` y borra lo que había antes en `rax`. La `q` del final significa 64 bits; `addl` sería de 32.
>
> `mnemonico` regresa `addq`, `subq` o `imulq`, y `nop` para cualquier otra cosa. La división la dejé como `nop` a propósito, porque `idivq` no sigue el mismo patrón: tiene un solo operando, divide la pareja `RDX:RAX`, y antes hay que extender el signo con `cqto`. Es uno de los antipatrones de la presentación.
>
> En `ejecutar_tac` leo el cuádruplo a mano: el nombre, el `=`, un literal, el operador y otro literal, sin nada sobrante al final. Los literales aceptan un `-` opcional y los leo en 64 bits con `strtoll`. Luego calculo como la CPU: `addq`, `subq` e `imulq` se quedan con los 64 bits bajos y dan la vuelta al desbordarse. En C, el desbordamiento con signo es comportamiento indefinido, así que hago la cuenta con `uint64_t` y convierto al final.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C11 compilado con `gcc -std=c11 -Wall -Wextra -Werror`, solo biblioteca estándar. El archivo se enlaza con un harness externo que ya tiene `main()`. Contrato en `api_sesion31.h`: `const char *mnemonico(char op)` y `long ejecutar_tac(const char *tac)`. |
| **Rol (R)** | Ingeniero de compiladores que empieza el backend x86-64. |
| **Especificación (E)** | Mapeo de TAC a x86-64: `mnemonico` devuelve el mnemónico AT&T de 64 bits (`+` addq, `-` subq, `*` imulq; desconocido `nop`); `ejecutar_tac` recibe `tN = A op B` con literales decimales con signo y devuelve el valor que daría la CPU; un cuádruplo mal formado vale 0. |
| **Output (O)** | Solo el código, sin `main()`, con su complejidad. |

### 2.2 Prompt Estructurado
```text
CONTEXTO: Programo en C11 y compilo con gcc -std=c11 -Wall -Wextra -Werror, así que
cualquier advertencia del compilador rompe la compilación. Solo puedo usar la
biblioteca estándar. Mi archivo se enlaza con un harness externo que ya tiene su
propio main(), por lo tanto mi código no debe declarar main().
El contrato está en api_sesion31.h y no lo puedo cambiar:

    const char *mnemonico(char op);
    long ejecutar_tac(const char *tac);

ROL: Actúa como ingeniero de compiladores que empieza el backend x86-64.

ESPECIFICACIÓN:
1. mnemonico devuelve el mnemónico AT&T de 64 bits del operador: + addq,
   - subq, * imulq. Un operador desconocido devuelve "nop".
2. ejecutar_tac recibe un cuádruplo de texto "tN = A op B", donde A y B son
   literales decimales con signo, y devuelve el valor que daría la CPU al
   ejecutarlo.
3. Si el cuádruplo está mal formado, devuelve 0.

OUTPUT: Devuelve únicamente el bloque de código C con los #include necesarios y sin
main(), seguido de la complejidad de cada función.
```

---

## 3. Código Devuelto por el Modelo
Modelo consultado: Claude (Anthropic), 1 de diciembre de 2026, con el prompt de la sección 2.2.

```c
#include "api_sesion31.h"
#include <stdio.h>

/* Mnemonico AT&T de 64 bits para cada operador del TAC. */
const char *mnemonico(char op) {
    switch (op) {
        case '+': return "addq";
        case '-': return "subq";
        case '*': return "imulq";
        case '/': return "idivq";
        default:  return "nop";
    }
}

/* Ejecuta un cuadruplo "tN = A op B" con literales y devuelve el resultado.
 * Si el cuadruplo esta mal formado devuelve 0. */
long ejecutar_tac(const char *tac) {
    if (tac == NULL) return 0;

    char destino[32];
    long a = 0, b = 0;
    char op = 0;

    if (sscanf(tac, "%31s = %ld %c %ld", destino, &a, &op, &b) != 4) {
        return 0;
    }

    switch (op) {
        case '+': return a + b;
        case '-': return a - b;
        case '*': return a * b;
        case '/': return (b != 0) ? a / b : 0;
        default:  return 0;
    }
}
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Ejecución de operaciones aritméticas en CPU

### Salida del harness
Celda `gcc -std=c11 -Wall -Wextra -Werror harness_sesion31_c.c artesano_sesion31_c.c`:
```text
=== AUDITORIA SESION 31 - Mapeo de TAC a instrucciones mov/add/sub ===
Caso                               esperado:              obtenido:              resultado
[ 1] mnemonico('+')                     esperado: addq         obtenido: addq         OK
[ 2] mnemonico('*')                     esperado: imulq        obtenido: imulq        OK
[ 3] mnemonico('?')                     esperado: nop          obtenido: nop          OK
[ 4] ejecutar_tac("t0 = 4 + 5")         esperado: 9            obtenido: 9            OK
[ 5] ejecutar_tac("t1 = 10 - 25")       esperado: -15          obtenido: -15          OK
[ 6] ejecutar_tac("t2 = 7 * 6")         esperado: 42           obtenido: 42           OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion31.md
```

La celda con `ia_sesion31_c.c` dio exactamente la misma salida, línea por línea, y las dos compilaron sin advertencias.

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

Las casillas son de mi versión. La de la IA se cae con `-2147483648 / -1` en Windows, como explico en el reporte.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> La IA cumplió los seis casos. También coincidimos en `t0 = 4 +5` (9), `-4 * 5` (-20) y `10 - -25` (35), y las dos regresaron 0 con `t0 = - + 5`, con `t0 = 4 +` y con el operador `%`.
>
> La IA agregó la división por su cuenta: `mnemonico('/')` dio `idivq` y `ejecutar_tac("t0 = 7 / 2")` dio 3. En el prompt solo puse `+`, `-` y `*`. El problema es que `idivq` no se usa como `addq`: necesita `cqto` y trabaja con `RDX:RAX`, así que quien use `mnemonico` para escribir `idivq %rbx, %rax` genera un ensamblador que no es válido. Peor fue `t0 = -2147483648 / -1`: en Windows, donde `long` es de 32 bits, el probe se cerró con el código `0xC0000095`, la excepción de desbordamiento de enteros, igual que en la sesión 28. La IA protegió `b == 0`, pero no esa otra división. En la CPU, `idiv` también lanza una excepción con ese desbordamiento; por eso un compilador no debe ejecutarla él mismo mientras compila.
>
> La IA también acepta de más. Usa `sscanf`, que deja de leer cuando termina el formato e ignora el resto: `t0 = 4 + 5 basura` y `t0 = 4 + 5x` dieron 9, y `+4 + 5` también. El contrato dice que un cuádruplo mal formado vale 0. Mi versión revisa que no quede nada después del segundo literal.
>
> El error que tenía yo estaba en el nombre. Leí "tN" al pie de la letra: una `t` y dígitos. Pero nuestro TAC usa `_t0` desde la sesión 21, y el harness solo prueba con `t0`. Con `_t3 = 4 + 5` y `x = 4 + 5`, mi primera versión regresó 0. La IA lee el nombre con `%31s` y dio 9. Lo cambié para aceptar un nombre con letras, dígitos y `_`.
>
> Ninguna de las dos se salva del `long`. Con `t0 = 3000000000 + 3000000000`, `addq` daría 6000000000, pero en Windows las dos regresaron 1705032704, y `2147483647 + 1` dio -2147483648. En Windows `long` es de 32 bits: es como si el tipo de retorno del contrato usara `addl` en vez de `addq`, el antipatrón de los sufijos de tamaño. En Linux, que es donde corre Colab, `long` es de 64 bits.

---
**Firma digital:** OscardMQ
