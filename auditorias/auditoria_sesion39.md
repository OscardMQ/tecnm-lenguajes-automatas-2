# Bitácora de Requerimientos y Auditoría IA — Sesión 39
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Auditoría de Rendimiento y Memoria  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Oscar Mauricio Matos Quintana  
**Matrícula:** 24390862  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Inspección de tiempos y fugas de memoria  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> En `bloques_arena` primero descarto los datos imposibles: objetos negativos, o un tamaño o un bloque menor o igual a 0. Así evito dividir entre cero. Sin objetos regreso 0.
>
> Para el cálculo multiplico objetos por tamaño en `long long`, porque con valores grandes el producto no cabe en `int`. Por ejemplo, 100000 por 100000 da diez mil millones. Luego divido entre el tamaño del bloque. La división entera redondea hacia abajo, así que si el residuo no es 0 sumo un bloque más, que es el que se reserva completo aunque le sobre espacio.
>
> En `fugas_en_log` llevo un contador de reservas vivas: `m` suma y `f` resta. Si el contador queda negativo en cualquier momento, regreso -1, porque se liberó algo que no se había reservado. Eso cubre también `"f m"`, que al final queda en 0 pero empieza mal. Me salto los espacios, y cada evento debe medir una sola letra: si después de la letra no viene un espacio o el `\0`, como en `"mf"`, el token es inválido. `NULL` también da -1.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C11 compilado con `gcc -std=c11 -Wall -Wextra -Werror`, solo biblioteca estándar. El archivo se enlaza con un harness externo que ya tiene `main()`. Contrato en `api_sesion39.h`: `int bloques_arena(int objetos, int tamano, int bloque)` e `int fugas_en_log(const char *log)`. |
| **Rol (R)** | Ingeniero de compiladores que audita el uso de memoria del compilador: arenas y fugas. |
| **Especificación (E)** | Memoria: `bloques_arena` regresa cuántos bloques de arena hacen falta para un lote de objetos, redondeando hacia arriba y con 0 si no hay objetos; `fugas_en_log` regresa cuántas reservas (`m`) quedaron sin liberación (`f`), o -1 si hay más liberaciones que reservas o un token que no es `m` ni `f`. |
| **Output (O)** | Solo el código, sin `main()`, con su complejidad. |

### 2.2 Prompt Estructurado
```text
CONTEXTO: Programo en C11 y compilo con gcc -std=c11 -Wall -Wextra -Werror, así que
cualquier advertencia del compilador rompe la compilación. Solo puedo usar la
biblioteca estándar. Mi archivo se enlaza con un harness externo que ya tiene su
propio main(), por lo tanto mi código no debe declarar main().
El contrato está en api_sesion39.h y no lo puedo cambiar:

    int bloques_arena(int objetos, int tamano, int bloque);
    int fugas_en_log(const char *log);

ROL: Actúa como ingeniero de compiladores que audita el uso de memoria del
compilador: arenas y fugas.

ESPECIFICACIÓN:
1. bloques_arena recibe cuántos objetos hay, el tamaño en bytes de cada uno y el
   tamaño del bloque de la arena, y regresa cuántos bloques hacen falta. Cada
   bloque se llena antes de pedir el siguiente y se reserva completo aunque sobre
   espacio. Si no hay objetos, no se reserva ningún bloque.
2. fugas_en_log recibe una bitácora de tokens separados por espacios: m es una
   reserva y f una liberación. Regresa cuántas reservas quedaron sin liberar.
3. Si hay más liberaciones que reservas o algún token que no sea m ni f, la
   bitácora es inconsistente y fugas_en_log regresa -1.

OUTPUT: Devuelve únicamente el bloque de código C con los #include necesarios y sin
main(), seguido de la complejidad de cada función. Contesta directo, sin usar
herramientas ni archivos.
```

---

## 3. Código Devuelto por el Modelo
Modelo consultado: Claude (Anthropic), 10 de diciembre de 2026, con el prompt de la sección 2.2, en una consulta aparte que no tenía el harness ni la versión de la Fase 1. El código va tal como lo devolvió. Reportó O(1) en tiempo y espacio para `bloques_arena`, y O(n) en tiempo y O(1) en espacio para `fugas_en_log`.

```c
#include <ctype.h>
#include <stddef.h>
#include "api_sesion39.h"

int bloques_arena(int objetos, int tamano, int bloque)
{
    if (objetos <= 0)
        return 0;
    if (tamano <= 0 || bloque < tamano)
        return -1; /* el objeto no cabe en un bloque: no hay arena posible */

    int por_bloque = bloque / tamano; /* un objeto no se parte entre bloques */
    return objetos / por_bloque + (objetos % por_bloque != 0);
}

int fugas_en_log(const char *log)
{
    if (log == NULL)
        return -1;

    int vivas = 0;
    for (const char *p = log; *p != '\0'; p++) {
        if (isspace((unsigned char)*p))
            continue;
        if ((*p != 'm' && *p != 'f') ||
            (p[1] != '\0' && !isspace((unsigned char)p[1])))
            return -1; /* el token no es exactamente "m" ni "f" */
        vivas += (*p == 'm') ? 1 : -1;
        if (vivas < 0)
            return -1; /* se libera algo que nunca se reservó */
    }
    return vivas;
}
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Compilación de programas largos

### Salida del harness
Celda `gcc -std=c11 -Wall -Wextra -Werror harness_sesion39_c.c artesano_sesion39_c.c`:
```text
=== AUDITORIA SESION 39 - Inspeccion de tiempos y fugas de memoria ===
Caso                               esperado:              obtenido:              resultado
[ 1] bloques_arena(1000, 32, 4096)      esperado: 8            obtenido: 8            OK
[ 2] bloques_arena(10, 32, 1024)        esperado: 1            obtenido: 1            OK
[ 3] bloques_arena(0, 32, 4096)         esperado: 0            obtenido: 0            OK
[ 4] fugas_en_log("m f")                esperado: 0            obtenido: 0            OK
[ 5] fugas_en_log("m m f")              esperado: 1            obtenido: 1            OK
[ 6] fugas_en_log("f")                  esperado: -1           obtenido: -1           OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion39.md
```

La celda con `ia_sesion39_c.c` dio exactamente la misma salida, línea por línea, y las dos compilaron sin advertencias.

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> La IA cumplió los seis casos, pero entendió distinto la regla de los bloques. La Fase 1 cuenta bytes: junta todo y lo reparte en bloques. La IA cuenta objetos: un objeto no se parte entre dos bloques, así que calcula cuántos caben en uno (`bloque / tamano`) y redondea hacia arriba. Con los casos del harness las dos dan lo mismo, porque 32 divide a 4096 y a 1024. La IA explicó esa suposición en su respuesta.
>
> Se corrió un programa extra con las dos versiones:
>
> - Coinciden en `(128, 32, 4096)`, que da 1 justo sin sumar de más, en `(129, 32, 4096)`, que da 2, y en `(3, 40, 100)`.
> - Con `(5, 40, 100)` la Fase 1 da 2 y la IA da 3. Son 200 bytes, pero en cada bloque de 100 solo caben dos objetos de 40. Ese caso muestra la diferencia.
> - Con un objeto más grande que el bloque, como `(1, 5000, 4096)`, la Fase 1 da 2 y la IA da -1, porque ese objeto no cabe en ningún bloque. Lo mismo pasa con `(100000, 100000, 4096)`.
> - Con objetos negativos, la Fase 1 da -1 y la IA da 0, porque la IA revisa primero `objetos <= 0`. Con `bloque` en 0 ninguna de las dos divide entre cero.
> - La Fase 1 tiene un error con resultados enormes: `(INT_MAX, 2, 1)` necesita más bloques de los que caben en un `int`, y la conversión regresó -2. Con la regla de la IA ese caso da -1, porque el objeto no cabe en el bloque.
>
> Pienso que la regla de la IA describe mejor una arena real, donde cada objeto tiene que quedar completo dentro de un bloque. La Fase 1 sigue la lectura más simple de "redondear hacia arriba". El contrato no lo aclara y el harness no distingue entre las dos.
>
> En `fugas_en_log` las dos dieron lo mismo con `""`, `"m m m"`, `"m f m f"`, `"f m"`, `"m f f m"`, espacios repetidos, `"mf"`, `"mm f"`, `"m x"`, `"M"`, una bitácora de 999999 eventos y `NULL`. Las dos revisan el contador en cada paso, no solo al final. La única diferencia vuelve a ser el separador: con `"m\tf"` la Fase 1 da -1 y la IA da 0, porque la IA acepta cualquier blanco.
>
> De los puntos de falla de la diapositiva, la fuga acumulativa es lo que mide `fugas_en_log` y el crecimiento O(n²) no aparece, porque las dos recorren el texto una sola vez. Los punteros colgantes no se pueden ver con una bitácora de `m` y `f`, porque no dice qué bloque se libera; para eso hace falta Valgrind.

---
**Firma digital:** OscardMQ
