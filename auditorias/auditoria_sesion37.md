# Bitácora de Requerimientos y Auditoría IA — Sesión 37
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Integración de Pipeline del Compilador  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Oscar Mauricio Matos Quintana  
**Matrícula:** 24390862  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Conexión de Frontend, TAC y Backend  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> La restricción principal es el buffer: si el texto no cabe, no se puede escribir nada, ni siquiera una parte. Por eso la función trabaja en dos pasos. Primero suma con `strlen` lo que mide cada línea, y solo si el total más el `\0` cabe en `cap` empieza a escribir. Si se escribiera directo, al faltar espacio quedaría un ensamblador cortado o se pasaría del final del buffer.
>
> El nombre se cuenta dos veces, porque aparece en `.globl` y en la etiqueta. El número no tiene un largo fijo, así que la línea `movq $<retorno>, %rax` se arma aparte con `snprintf` en un arreglo de 64 bytes, donde cabe cualquier `int`, y después se mide como las demás. En ese `snprintf` el registro va como `%%rax`, porque un solo `%` se tomaría como formato.
>
> Para escribir, `salida[0] = '\0'` deja el buffer como texto vacío, porque `strcat` necesita encontrar un `\0` para saber dónde pegar. Antes de todo se revisa que `nombre` y `salida` no sean `NULL` y que `cap` sea mayor que 0. Esa última revisión también hace falta para convertir `cap` a `size_t`: un negativo se volvería un número enorme y parecería que todo cabe.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C11 compilado con `gcc -std=c11 -Wall -Wextra -Werror`, solo biblioteca estándar. El archivo se enlaza con un harness externo que ya tiene `main()`. Contrato en `api_sesion37.h`: `int emitir_funcion(const char *nombre, int retorno, char *salida, int cap)`. |
| **Rol (R)** | Ingeniero de compiladores que escribe la etapa final del backend: la que emite el archivo de ensamblador x86-64 en sintaxis AT&T. |
| **Especificación (E)** | Emisor de ensamblador: `emitir_funcion` escribe en `salida` un `.s` completo con `.text`, `.globl <nombre>`, `<nombre>:`, `pushq %rbp`, `movq %rsp, %rbp`, `movq $<retorno>, %rax`, `leave` y `ret`, cada pieza en su línea. Devuelve 0 si todo sale bien y -1, sin escribir nada, si falta espacio o algún puntero es `NULL`. |
| **Output (O)** | Solo el código, sin `main()`, con su complejidad. |

### 2.2 Prompt Estructurado
```text
CONTEXTO: Programo en C11 y compilo con gcc -std=c11 -Wall -Wextra -Werror, así que
cualquier advertencia del compilador rompe la compilación. Solo puedo usar la
biblioteca estándar. Mi archivo se enlaza con un harness externo que ya tiene su
propio main(), por lo tanto mi código no debe declarar main().
El contrato está en api_sesion37.h y no lo puedo cambiar:

    int emitir_funcion(const char *nombre, int retorno, char *salida, int cap);

ROL: Actúa como ingeniero de compiladores que escribe la etapa final del backend:
la que emite el archivo de ensamblador x86-64 en sintaxis AT&T.

ESPECIFICACIÓN:
1. emitir_funcion recibe el nombre de una función y el entero que debe devolver, y
   escribe en salida, un buffer de cap bytes, un ensamblador completo.
2. La salida empieza en .text y contiene, en este orden: .globl <nombre>,
   <nombre>:, pushq %rbp, movq %rsp, %rbp, movq $<retorno>, %rax, leave y ret.
3. Cada pieza va en su propia línea, terminada en salto de línea.
4. Si todo sale bien devuelve 0. Si falta espacio en el buffer o algún puntero es
   NULL, no escribe nada en salida y devuelve -1.

OUTPUT: Devuelve únicamente el bloque de código C con los #include necesarios y sin
main(), seguido de la complejidad de cada función. Contesta directo, sin usar
herramientas ni archivos.
```

---

## 3. Código Devuelto por el Modelo
Modelo consultado: Claude (Anthropic), 8 de diciembre de 2026, con el prompt de la sección 2.2, en una consulta aparte que no tenía el harness ni la versión de la Fase 1. El código va tal como lo devolvió. Reportó tiempo O(n), donde n es la longitud del nombre, y espacio adicional O(1).

```c
#include <stddef.h>
#include <stdio.h>

#include "api_sesion37.h"

/* Plantilla del ensamblador: %s es el nombre, %d el valor de retorno. */
static const char PLANTILLA[] =
    ".text\n"
    ".globl %s\n"
    "%s:\n"
    "pushq %%rbp\n"
    "movq %%rsp, %%rbp\n"
    "movq $%d, %%rax\n"
    "leave\n"
    "ret\n";

int emitir_funcion(const char *nombre, int retorno, char *salida, int cap)
{
    if (nombre == NULL || salida == NULL || cap <= 0) {
        return -1;
    }

    /* Primero se mide sin escribir, para no dejar salida a medias. */
    int largo = snprintf(NULL, 0, PLANTILLA, nombre, nombre, retorno);
    if (largo < 0 || largo >= cap) { /* >= porque falta contar el '\0' */
        return -1;
    }

    int escritos = snprintf(salida, (size_t)cap, PLANTILLA,
                            nombre, nombre, retorno);
    return escritos == largo ? 0 : -1;
}
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Compilación de código fuente a ASM

### Salida del harness
Celda `gcc -std=c11 -Wall -Wextra -Werror harness_sesion37_c.c artesano_sesion37_c.c`:
```text
=== AUDITORIA SESION 37 - Conexion de Frontend, TAC y Backend ===
Caso                               esperado:              obtenido:              resultado
[ 1] emitir_funcion("main", 7)          esperado: 0            obtenido: 0            OK
[ 2] salida .globl main                 esperado: 1            obtenido: 1            OK
[ 3] salida pushq %rbp                  esperado: 1            obtenido: 1            OK
[ 4] salida movq $7, %rax               esperado: 1            obtenido: 1            OK
[ 5] emitir_funcion(NULL)               esperado: -1           obtenido: -1           OK
[ 6] buffer de 16 bytes                 esperado: -1           obtenido: -1           OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion37.md
```

La celda con `ia_sesion37_c.c` dio exactamente la misma salida, línea por línea, y las dos compilaron sin advertencias.

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> La IA cumplió los seis casos y no omitió nada de lo que pide el contrato. Lo resolvió con otro método: una plantilla con las ocho líneas y dos llamadas a `snprintf`, la primera con `NULL` y 0 para medir y la segunda para escribir. La versión de la Fase 1 mide con `strlen` y escribe con `strcat`. La de la IA es más corta y tiene una ventaja: el texto está en un solo lugar. En la Fase 1 cada línea está escrita dos veces, una para medirla y otra para pegarla, y si alguien cambia una y olvida la otra, la medida queda mal.
>
> El harness solo prueba un buffer de 512 bytes y uno de 16, así que se corrió un programa extra con las dos versiones. La salida fue idéntica línea por línea:
>
> - El texto de `("main", 7)` ocupa 76 bytes con el `\0`. Con `cap = 76` las dos regresan 0 y con `cap = 75` regresan -1, sin tocar ningún byte del buffer. Es el límite donde fallaría quien olvide contar el `\0`.
> - Con `cap` igual a 1, 0, -5 e `INT_MIN`, y con `nombre` o `salida` en `NULL`, regresan -1 sin escribir.
> - Los retornos 0, -1, `INT_MAX` e `INT_MIN` salen completos, por ejemplo `movq $-2147483648, %rax`.
> - Un nombre de 3000 letras sale bien si cabe, y con 512 bytes se rechaza. Un nombre con `%s%d` se copia tal cual, sin tomarse como formato.
>
> También se ensambló lo que generan. Se guardó la salida en un `.s`, se compiló con gcc y se ejecutó: con retorno 7, 0, 42 y 255, el programa terminó con ese mismo código de salida en las dos versiones.
>
> El caso borde que no cubre ninguna de las dos es el nombre inválido. Con un nombre vacío, con `mi funcion` o con `1f` regresan 0, pero el ensamblador rechaza el archivo. El contrato no lo pide y en el compilador el nombre ya viene revisado por el lexer, así que no lo cambié.
>
> Hay cosas que le tocan a quien llama a la función. Una es no emitir nada si el análisis semántico encontró errores, que es el primer punto de falla de la diapositiva. La otra es evitar que un nombre choque con uno de la biblioteca de C, que es el tercero. El segundo, olvidar `.globl`, sí queda cubierto: sin esa línea el enlazador no encuentra `main`.

---
**Firma digital:** OscardMQ
