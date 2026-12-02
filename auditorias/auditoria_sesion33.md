# Bitácora de Requerimientos y Auditoría IA — Sesión 33
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Derramamiento a Memoria (Spilling)  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Oscar Mauricio Matos Quintana  
**Matrícula:** 24390862  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Manejo de pila ante agotamiento de registros  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> Cuando hay más valores vivos que registros, los que no caben se derraman a la pila. `ranuras_derrame` es solo `vivas - registros` si sobran valores, y 0 si caben todos. El contrato dice que nunca se reserva de más ni de menos. Por eso no redondeo nada aquí: alinear el marco a 16 bytes le toca al prólogo de la sesión 34, cuando ya se suman todas las ranuras.
>
> Lo que cuidé fueron los números raros. Si `registros` llega negativo, lo trato como 0, para que no dé más ranuras que valores, y así `vivas - registros` ya no se puede desbordar.
>
> Para elegir la víctima uso la heurística de la diapositiva: se va a la pila el valor cuyo próximo uso está más lejos, porque es el que más tarda en hacer falta. Recorro el arreglo una vez y solo cambio de víctima con `>` estricto. Así, en un empate se queda el índice menor sin hacer nada especial.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C11 compilado con `gcc -std=c11 -Wall -Wextra -Werror`, solo biblioteca estándar. El archivo se enlaza con un harness externo que ya tiene `main()`. Contrato en `api_sesion33.h`: `int ranuras_derrame(int vivas, int registros)` e `int victima_desalojo(const int *proximos, int n)`. |
| **Rol (R)** | Ingeniero de compiladores que maneja el derrame de registros a la pila. |
| **Especificación (E)** | Derrame: `ranuras_derrame` devuelve cuántos valores vivos no caben en los registros (0 si caben todos); `victima_desalojo` devuelve el índice del valor con el próximo uso más lejano, con empate para el índice menor; un arreglo vacío o `NULL` devuelve -1. |
| **Output (O)** | Solo el código, sin `main()`, con su complejidad. |

### 2.2 Prompt Estructurado
```text
CONTEXTO: Programo en C11 y compilo con gcc -std=c11 -Wall -Wextra -Werror, así que
cualquier advertencia del compilador rompe la compilación. Solo puedo usar la
biblioteca estándar. Mi archivo se enlaza con un harness externo que ya tiene su
propio main(), por lo tanto mi código no debe declarar main().
El contrato está en api_sesion33.h y no lo puedo cambiar:

    int ranuras_derrame(int vivas, int registros);
    int victima_desalojo(const int *proximos, int n);

ROL: Actúa como ingeniero de compiladores que maneja el derrame de registros a
la pila en un backend x86-64. Cada ranura de derrame es de 8 bytes en el marco.

ESPECIFICACIÓN:
1. ranuras_derrame recibe cuántos valores están vivos y cuántos registros hay, y
   devuelve cuántas ranuras de derrame hacen falta. Si los valores caben en los
   registros, devuelve 0.
2. victima_desalojo recibe en proximos la distancia al próximo uso de cada valor
   y devuelve el índice del valor que se debe mandar a la pila: el de próximo
   uso más lejano. Si hay empate, gana el índice menor.
3. Si el arreglo es NULL o está vacío, victima_desalojo devuelve -1.

OUTPUT: Devuelve únicamente el bloque de código C con los #include necesarios y sin
main(), seguido de la complejidad de cada función.
```

---

## 3. Código Devuelto por el Modelo
Modelo consultado: Claude (Anthropic), 2 de diciembre de 2026, con el prompt de la sección 2.2.

```c
#include "api_sesion33.h"
#include <stddef.h>

/* Calcula cuantas ranuras de derrame de 8 bytes necesita la funcion.
 * El numero se redondea a par para que el area de derrame mantenga
 * la alineacion de 16 bytes que exige la ABI x86-64. */
int ranuras_derrame(int vivas, int registros) {
    if (vivas <= registros) {
        return 0;
    }
    int exceso = vivas - registros;
    return (exceso + 1) & ~1;  /* redondeo a multiplo de 2 ranuras (16 bytes) */
}

/* Devuelve el indice del valor con el proximo uso mas lejano.
 * En caso de empate se queda el indice menor. Sin valores: -1. */
int victima_desalojo(const int *proximos, int n) {
    if (proximos == NULL || n <= 0) {
        return -1;
    }

    int victima = 0;
    for (int i = 1; i < n; i++) {
        if (proximos[i] > proximos[victima]) {
            victima = i;
        }
    }
    return victima;
}

/* Complejidad:
 * ranuras_derrame: O(1).
 * victima_desalojo: O(n), un solo recorrido del arreglo. */
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Estrés con más de 10 variables activas

### Salida del harness
Celda `gcc -std=c11 -Wall -Wextra -Werror harness_sesion33_c.c artesano_sesion33_c.c`:
```text
=== AUDITORIA SESION 33 - Manejo de pila ante agotamiento de registros ===
Caso                               esperado:              obtenido:              resultado
[ 1] ranuras_derrame(12, 8)             esperado: 4            obtenido: 4            OK
[ 2] ranuras_derrame(10, 8)             esperado: 2            obtenido: 2            OK
[ 3] ranuras_derrame(3, 8)              esperado: 0            obtenido: 0            OK
[ 4] victima_desalojo({1,9,4}, 3)       esperado: 1            obtenido: 1            OK
[ 5] victima_desalojo({2,2,2}, 3)       esperado: 0            obtenido: 0            OK
[ 6] victima_desalojo(NULL, 0)          esperado: -1           obtenido: -1           OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion33.md
```

La celda con `ia_sesion33_c.c` dio exactamente la misma salida, línea por línea, y las dos compilaron sin advertencias.

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> La IA cumplió los seis casos. En `victima_desalojo` coincidimos en todo: `{3,7,7,1}` dio 1 (empate resuelto por el índice menor), `{5}` dio 0 y `n = 0` dio -1.
>
> La falla de la IA está en `ranuras_derrame`. Por su cuenta redondea a un número par de ranuras "para mantener la alineación de 16 bytes": con `(9, 8)` dio 2, con `(11, 8)` dio 4 y con `(5, 0)` dio 6. El contrato dice que solo se cuentan los valores que no caben, y la diapositiva dice "nunca reserva de más ni de menos". El harness no lo detecta porque sus tres casos dan 4, 2 y 0, que ya son pares. Además, la alineación es del marco completo, no del área de derrame: si el prólogo de la sesión 34 vuelve a redondear el total, se reserva espacio dos veces. Puse en el prompt que cada ranura es de 8 bytes, y creo que de ahí sacó la idea.
>
> La IA tampoco cuida los negativos: con `(5, -3)` reservó 8 ranuras para 5 valores, y con `(2147483647, -1)` y `(10, -2147483648)` la resta se desbordó y regresó números negativos, -2147483648 y -2147483638. Un tamaño negativo deja el área de derrame encima de otras ranuras, que es el segundo punto de falla de la diapositiva. Mi versión dio 5, 2147483647 y 10.
>
> El error que tenía yo estaba en el arreglo vacío. Mi primera versión regresaba -1 solo con `n == 0`, así que con `n = -3` regresaba 0, una víctima que no existe. El compilador mandaría a la pila un valor que no está. La IA revisa `n <= 0` y regresó -1. Lo cambié igual.
>
> Hay cosas que este contrato no ve. Ninguna de las dos sabe qué registros no se pueden desalojar, como `%rbp` y `%rsp`; eso lo tiene que filtrar quien llama (primer punto de falla). Y un valor que ya no se vuelve a usar no se debería derramar, solo liberar su registro: con `{3, -1, 5}` las dos eligieron el índice 2, aunque el registro del índice 1 se podría usar sin escribir nada en la pila.

---
**Firma digital:** OscardMQ
