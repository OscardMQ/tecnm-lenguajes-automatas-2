# Bitácora de Requerimientos y Auditoría IA — Sesión 35
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Paso de Argumentos por Registro  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Oscar Mauricio Matos Quintana  
**Matrícula:** 24390862  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Mapeo a registros RDI, RSI, RDX, RCX, R8, R9  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> Los registros están en dos tablas fijas: seis para enteros y punteros (`%rdi`, `%rsi`, `%rdx`, `%rcx`, `%r8`, `%r9`) y ocho para flotantes (`%xmm0` a `%xmm7`). El índice es la posición del argumento dentro de su banco y empieza en 0. Lo deduje del harness: `(3, 'f')` espera `%xmm3`, y eso solo sale si los flotantes llevan su propia cuenta, como dice la regla del "contador independiente". Si el índice ya no cabe en su tabla, regreso `pila`.
>
> El contrato no dice qué hacer con un índice negativo o con un tipo que no sea `'e'` ni `'f'`. En los dos casos regreso `ninguno`, lo mismo que el esqueleto, para que el error se note y no se mande un valor a un registro que no le toca.
>
> En `en_pila`, los enteros son `total - flotantes`, y cada banco se cuenta por separado: los enteros que pasan de 6 y los flotantes que pasan de 8. Por eso `en_pila(7, 3)` da 0: son 4 enteros y 3 flotantes, y todos caben. Si `total` o `flotantes` son negativos, o hay más flotantes que argumentos, esa firma no existe y regreso -1, como en la sesión 34. Esa revisión también evita que la resta se desborde.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C11 compilado con `gcc -std=c11 -Wall -Wextra -Werror`, solo biblioteca estándar. El archivo se enlaza con un harness externo que ya tiene `main()`. Contrato en `api_sesion35.h`: `const char *registro_argumento(int indice, char tipo)` e `int en_pila(int total, int flotantes)`. |
| **Rol (R)** | Ingeniero de compiladores que genera las llamadas a función del backend x86-64 con la ABI System V. |
| **Especificación (E)** | Paso de argumentos: `registro_argumento` devuelve el registro AT&T del argumento según su índice dentro de su banco (`'e'`: `%rdi` a `%r9`; `'f'`: `%xmm0` a `%xmm7`) o `pila` si el banco ya se llenó; `en_pila` devuelve cuántos argumentos de una firma van a la pila, contando cada banco por separado. |
| **Output (O)** | Solo el código, sin `main()`, con su complejidad. |

### 2.2 Prompt Estructurado
```text
CONTEXTO: Programo en C11 y compilo con gcc -std=c11 -Wall -Wextra -Werror, así que
cualquier advertencia del compilador rompe la compilación. Solo puedo usar la
biblioteca estándar. Mi archivo se enlaza con un harness externo que ya tiene su
propio main(), por lo tanto mi código no debe declarar main().
El contrato está en api_sesion35.h y no lo puedo cambiar:

    const char *registro_argumento(int indice, char tipo);
    int en_pila(int total, int flotantes);

ROL: Actúa como ingeniero de compiladores que genera las llamadas a función en un
backend x86-64 con la ABI System V.

ESPECIFICACIÓN:
1. registro_argumento recibe la posición de un argumento dentro de su banco,
   empezando en 0, y su tipo: 'e' para entero o puntero y 'f' para float o
   double. Devuelve el nombre AT&T del registro que le toca.
2. Los enteros usan %rdi, %rsi, %rdx, %rcx, %r8 y %r9, en ese orden. Los
   flotantes usan %xmm0 a %xmm7, con un contador independiente del de enteros.
3. Si el banco ya se llenó (séptimo entero o noveno flotante), devuelve "pila".
   Un índice negativo devuelve "ninguno".
4. en_pila recibe cuántos argumentos tiene una firma en total y cuántos de ellos
   son flotantes, y devuelve cuántos terminan en la pila.

OUTPUT: Devuelve únicamente el bloque de código C con los #include necesarios y sin
main(), seguido de la complejidad de cada función.
```

---

## 3. Código Devuelto por el Modelo
Modelo consultado: Claude (Anthropic), 5 de diciembre de 2026, con el prompt de la sección 2.2.

```c
#include "api_sesion35.h"

#define MAX_REG_ENTEROS   6
#define MAX_REG_FLOTANTES 8

/* Registros de argumentos de la ABI System V x86-64, en orden. */
static const char *const REG_ENTEROS[MAX_REG_ENTEROS] = {
    "%rdi", "%rsi", "%rdx", "%rcx", "%r8", "%r9"
};

static const char *const REG_FLOTANTES[MAX_REG_FLOTANTES] = {
    "%xmm0", "%xmm1", "%xmm2", "%xmm3", "%xmm4", "%xmm5", "%xmm6", "%xmm7"
};

/* Devuelve el registro del argumento numero 'indice' (desde 0) de su banco.
 * 'f' = float/double (banco SSE); cualquier otro tipo se trata como
 * entero o puntero (banco de proposito general). */
const char *registro_argumento(int indice, char tipo) {
    if (indice < 0) {
        return "ninguno";
    }
    if (tipo == 'f') {
        return (indice < MAX_REG_FLOTANTES) ? REG_FLOTANTES[indice] : "pila";
    }
    return (indice < MAX_REG_ENTEROS) ? REG_ENTEROS[indice] : "pila";
}

/* Cuenta los argumentos que no caben en registros: los enteros que pasan
 * de 6 y los flotantes que pasan de 8, cada banco por separado. */
int en_pila(int total, int flotantes) {
    int enteros = total - flotantes;
    int pila = 0;

    if (enteros > MAX_REG_ENTEROS) {
        pila += enteros - MAX_REG_ENTEROS;
    }
    if (flotantes > MAX_REG_FLOTANTES) {
        pila += flotantes - MAX_REG_FLOTANTES;
    }
    return pila;
}

/* Complejidad:
 * registro_argumento: O(1).
 * en_pila: O(1). */
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Funciones con múltiples parámetros

### Salida del harness
Celda `gcc -std=c11 -Wall -Wextra -Werror harness_sesion35_c.c artesano_sesion35_c.c`:
```text
=== AUDITORIA SESION 35 - Mapeo a registros RDI, RSI, RDX, RCX, R8, R9 ===
Caso                               esperado:              obtenido:              resultado
[ 1] registro_argumento(0, 'e')         esperado: %rdi         obtenido: %rdi         OK
[ 2] registro_argumento(5, 'e')         esperado: %r9          obtenido: %r9          OK
[ 3] registro_argumento(3, 'f')         esperado: %xmm3        obtenido: %xmm3        OK
[ 4] registro_argumento(6, 'e')         esperado: pila         obtenido: pila         OK
[ 5] en_pila(8, 0)                      esperado: 2            obtenido: 2            OK
[ 6] en_pila(7, 3)                      esperado: 0            obtenido: 0            OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion35.md
```

La celda con `ia_sesion35_c.c` dio exactamente la misma salida, línea por línea, y las dos compilaron sin advertencias.

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

Las casillas son de mi versión. La de la IA manda a un registro de enteros cualquier tipo que no sea `'f'` y no revisa la firma en `en_pila`, como explico en el reporte.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> La IA cumplió los seis casos y también compiló con `-O2 -Wconversion -Wshadow`. En los bordes de los dos bancos coincidimos: `(5, 'e')` dio `%r9`, `(6, 'e')` dio `pila`, `(7, 'f')` dio `%xmm7`, y `(8, 'f')` y `(9, 'f')` dieron `pila`. Con índice -1, las dos regresamos `ninguno`. Con firmas válidas `en_pila` también coincidió: `(14, 8)` dio 0, `(9, 9)` dio 1 y `(20, 10)` dio 6.
>
> La primera falla de la IA está en el tipo. Solo revisa `'f'`, y cualquier otro carácter lo trata como entero, según su propio comentario. Con `(0, 'F')`, `(0, 'd')` y `(0, '\0')` regresó `%rdi`, y con `(2, 'x')` regresó `%rdx`. Si el backend se equivoca de letra, un `double` viaja en un registro de enteros y la función llamada lo busca en `%xmm0`. El programa no truena, pero trabaja con valores cambiados, que es lo que advierte la diapositiva. Mi versión regresa `ninguno`. En el prompt no dije qué hacer con un tipo inválido, y la IA decidió por su cuenta.
>
> La segunda falla está en `en_pila`: no revisa que la firma exista. Con `(3, 5)` y `(-3, 0)` dio 0, y con `(10, -4)` dio 8, o sea, 6 argumentos en registros y 8 en la pila para una firma de 10. Con `(2147483647, -1)` la resta `total - flotantes` se desborda. Sin opciones regresó 0, pero con `-fsanitize=signed-integer-overflow -fsanitize-undefined-trap-on-error` el programa se detiene justo en ese caso. Mi versión regresa -1 en los cuatro.
>
> El error que tenía yo estaba en el límite de los flotantes. La diapositiva dice que el noveno flotante ya no recibe registro, y en mi primera versión lo traduje como `indice > 8`. Pero el índice empieza en 0, así que el noveno flotante es el índice 8, y con `(8, 'f')` leía `FLOTANTES[8]`, fuera del arreglo. El probe tronó con *Segmentation fault* al imprimir lo que regresó, y con `-fsanitize=bounds` se detiene en esa llamada. El harness no lo detecta porque solo prueba `(3, 'f')`. La IA usa `indice < 8` y regresó `pila`. Lo corregí igual.
>
> Hay cosas que el contrato no ve. La tabla dice a qué registro va cada argumento, pero no en qué orden se cargan. En `f(g(x), y)`, la llamada a `g` usa `%rdi` y pisa lo que ya estaba ahí, que es el segundo punto de falla. Y antes de llamar a una función variádica como `printf` hay que poner en `%al` cuántos registros vectoriales se usaron (tercer punto de falla). Las dos cosas le tocan a quien genera la llamada, no a esta función.

---
**Firma digital:** OscardMQ
