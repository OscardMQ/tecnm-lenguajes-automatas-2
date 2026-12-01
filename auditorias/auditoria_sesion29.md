# Bitácora de Requerimientos y Auditoría IA — Sesión 29
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Optimización: Dead Code Elimination  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Oscar Mauricio Matos Quintana  
**Matrícula:** 24390862  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Detección de código inalcanzable  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> El código que va después de un salto incondicional nunca se ejecuta: el `GOTO` o el `RETURN` lo deja atrás. La regla es que, después de uno de ellos, todo está muerto hasta la siguiente etiqueta, porque a una etiqueta se puede llegar saltando desde otra parte.
>
> Lo que más cuidé fue qué cuenta como salto. `IFFALSE a GOTO L1` también dice `GOTO`, pero es condicional: si no salta, el programa sigue con la línea de abajo. Por eso solo cuento las líneas que **empiezan** con `GOTO `.
>
> Para compactar en el mismo arreglo uso dos índices: `w`, donde escribo, y `r`, lo que leo. `w` nunca pasa a `r`, así que no piso nada que no haya leído, y si son iguales no copio. Las posiciones que sobran al final las dejo vacías, para que no queden copias viejas. Las etiquetas nunca se borran: la diapositiva advierte que borrar el destino de un salto rompe el programa.
>
> La presentación también habla de variables muertas y de podar ramas como `if (0)`. Este laboratorio solo quita el código inalcanzable.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C11 compilado con `gcc -std=c11 -Wall -Wextra -Werror`, solo biblioteca estándar. El archivo se enlaza con un harness externo que ya tiene `main()`. Contrato en `api_sesion29.h`: `int eliminar_muerto(char lineas[][64], int n)`. |
| **Rol (R)** | Ingeniero de compiladores que escribe el pase de eliminación de código muerto. |
| **Especificación (E)** | Eliminación de código inalcanzable: después de un `GOTO` o `RETURN`, todo se descarta hasta la siguiente etiqueta (una línea que termina en `:`, siempre alcanzable); el `GOTO` o `RETURN` se conserva; se compacta en el mismo arreglo sin cambiar el orden; devuelve cuántas instrucciones quedaron; con `n` de 0 o negativo devuelve 0. |
| **Output (O)** | Solo el código, sin `main()`, con su complejidad. |

### 2.2 Prompt Estructurado
```text
CONTEXTO: Programo en C11 y compilo con gcc -std=c11 -Wall -Wextra -Werror, así que
cualquier advertencia del compilador rompe la compilación. Solo puedo usar la
biblioteca estándar. Mi archivo se enlaza con un harness externo que ya tiene su
propio main(), por lo tanto mi código no debe declarar main().
El contrato está en api_sesion29.h y no lo puedo cambiar:

    int eliminar_muerto(char lineas[][64], int n);

ROL: Actúa como ingeniero de compiladores que escribe el pase de eliminación de
código muerto.

ESPECIFICACIÓN:
1. eliminar_muerto recibe n instrucciones TAC en lineas y las compacta en el
   mismo arreglo, sin cambiar el orden de las que se quedan.
2. Después de una instrucción GOTO o RETURN, todo es inalcanzable hasta la
   siguiente etiqueta. El GOTO o el RETURN se conservan.
3. Una etiqueta termina en dos puntos (por ejemplo "L1:") y siempre es
   alcanzable.
4. Devuelve cuántas instrucciones quedaron. Si n es 0 o negativo, devuelve 0 sin
   leer el arreglo.

OUTPUT: Devuelve únicamente el bloque de código C con los #include necesarios y sin
main(), seguido de la complejidad de cada función.
```

---

## 3. Código Devuelto por el Modelo
Modelo consultado: Claude (Anthropic), 1 de diciembre de 2026, con el prompt de la sección 2.2.

```c
#include "api_sesion29.h"
#include <string.h>

/* Devuelve 1 si la instruccion es una etiqueta (termina en ':'). */
static int es_etiqueta(const char *instr) {
    size_t len = strlen(instr);
    return len > 0 && instr[len - 1] == ':';
}

/* Devuelve 1 si la instruccion transfiere el control de forma incondicional. */
static int es_salto_incondicional(const char *instr) {
    return strstr(instr, "GOTO") != NULL || strncmp(instr, "RETURN", 6) == 0;
}

int eliminar_muerto(char lineas[][64], int n) {
    if (lineas == NULL || n <= 0) return 0;

    int destino = 0;
    int inalcanzable = 0;

    for (int i = 0; i < n; i++) {
        /* Una etiqueta puede recibir el control: termina la zona inalcanzable. */
        if (es_etiqueta(lineas[i])) {
            inalcanzable = 0;
        }
        if (inalcanzable) {
            continue;
        }
        if (destino != i) {
            memmove(lineas[destino], lineas[i], sizeof lineas[i]);
        }
        destino++;
        if (es_salto_incondicional(lineas[destino - 1])) {
            inalcanzable = 1;
        }
    }
    return destino;
}
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Eliminación de bloques inalcanzables

### Salida del harness
Celda `gcc -std=c11 -Wall -Wextra -Werror harness_sesion29_c.c artesano_sesion29_c.c`:
```text
=== AUDITORIA SESION 29 - Eliminacion de codigo inalcanzable ===
Caso                               esperado:              obtenido:              resultado
[ 1] tras GOTO: nuevo tamano            esperado: 4            obtenido: 4            OK
[ 2] tras GOTO: etiqueta viva           esperado: L1:          obtenido: L1:          OK
[ 3] tras RETURN: nuevo tamano          esperado: 4            obtenido: 4            OK
[ 4] tras RETURN: etiqueta viva         esperado: L5:          obtenido: L5:          OK
[ 5] sin codigo muerto                  esperado: 3            obtenido: 3            OK
[ 6] lista vacia                        esperado: 0            obtenido: 0            OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion29.md
```

La celda con `ia_sesion29_c.c` dio exactamente la misma salida, línea por línea, y las dos compilaron sin advertencias.

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> La IA cumplió los seis casos y coincidimos en varias pruebas extra. Con dos `GOTO` seguidos, las dos versiones quitaron el segundo, porque ya no se alcanza. Con una zona muerta hasta el final y sin etiqueta, solo quedó `GOTO L9`. Y con `n = -3`, las dos regresaron 0 sin tocar el arreglo.
>
> El error grave fue de la IA. Detecta el salto con `strstr(instr, "GOTO")`, así que `IFFALSE _t0 GOTO L1` también le cuenta como salto incondicional. Con `_t0 = a < b`, `IFFALSE _t0 GOTO L1`, `x = 1`, `L1:` y `print x`, borró `x = 1`, que sí se ejecuta cuando `_t0` es verdadero. Eso cambia el programa: `x` nunca recibe su valor. El comentario de su función dice "de forma incondicional", pero `strstr` encuentra la palabra en cualquier parte de la línea. Es justo lo que generamos desde la sesión 24 para cada `if`, así que en el compilador rompería todos los `if`. Mi versión solo acepta las líneas que empiezan con `GOTO `.
>
> El error que tenía yo estaba en el `RETURN`. Lo comparaba con `strcmp(s, "RETURN")`, que solo reconoce el `RETURN` sin valor. Con `RETURN _t0`, como en la sesión 26, mi primera versión dejó `_t1 = 2` después del retorno. El resultado no cambia, pero ese código muerto se quedaba. La IA usa `strncmp(..., "RETURN", 6)` y sí lo quitó. Agregué el caso de `RETURN ` con valor.
>
> Hay otras dos cosas. La IA deja copias viejas después del nuevo tamaño: en el caso de `GOTO L9`, las posiciones 1 y 2 seguían diciendo `a = 1` y `b = 2`. No importa si quien llama usa el tamaño que regresa la función, pero un ciclo descuidado hasta `n` las vería como código vivo. Mi versión las deja vacías. La otra es que ninguna reconoce `goto L1` en minúsculas, que es el formato de Lenguajito en `gramatica.md`: ahí se quedó `print 99`. En el proyecto, la comparación tiene que ser con `goto ` e `ifFalso`.

---
**Firma digital:** OscardMQ
