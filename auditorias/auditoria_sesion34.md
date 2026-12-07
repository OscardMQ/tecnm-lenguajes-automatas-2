# Bitácora de Requerimientos y Auditoría IA — Sesión 34
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Marco de Pila y Prólogo/Epílogo  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Oscar Mauricio Matos Quintana  
**Matrícula:** 24390862  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Configuración de punteros RBP y RSP  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> Esta fase pedía programar sin IA y no la hice así: el código de `artesano_sesion34_c.c` lo escribió Claude (Anthropic). Lo que sigue explica cómo funciona ese código y qué restricciones tiene el problema.
>
> El `call` ya empujó la dirección de regreso (8 bytes) y el prólogo empuja `%rbp` (otros 8). Entre los dos son 16, así que ahí la pila vuelve a estar alineada, si el llamador la tenía alineada antes del `call`. Lo que la mueve son los k registros callee-saved, 8 bytes cada uno. Entonces N tiene que cumplir dos cosas: `N >= locales` y `(N + 8k) % 16 == 0`. El código redondea `locales + 8k` hacia arriba al múltiplo de 16 y le quita otra vez los `8k`.
>
> La diapositiva dice `(N + 8) % 16 == 0`, pero eso solo sale con un número impar de registros callee-saved. El harness lo confirma: `(8, 0)` espera 16 y `(8, 1)` espera 8. El código usa la regla general.
>
> Las cuentas van en `long long`, porque `8 * callee_saved` o `locales + 15` se pueden pasar de un `int`. Al final se revisa que N quepa en un `int`, ya que `subq` solo acepta un inmediato de 32 bits con signo; si no cabe, regresa -1. `epilogo` es la versión corta: `leave` hace `movq %rbp, %rsp` y `popq %rbp` en una sola instrucción, y `ret` regresa al llamador.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C11 compilado con `gcc -std=c11 -Wall -Wextra -Werror`, solo biblioteca estándar. El archivo se enlaza con un harness externo que ya tiene `main()`. Contrato en `api_sesion34.h`: `int marco_alineado(int locales, int callee_saved)` y `const char *epilogo(void)`. |
| **Rol (R)** | Ingeniero de compiladores que escribe el prólogo y el epílogo de las funciones en el backend x86-64. |
| **Especificación (E)** | Marco de pila: `marco_alineado` devuelve la N mínima de `subq $N, %rsp` que cubre las locales y deja `%rsp` alineado a 16 bytes después de `pushq %rbp` y de los k `pushq` de registros callee-saved; un valor negativo devuelve -1. `epilogo` devuelve exactamente `leave; ret`. |
| **Output (O)** | Solo el código, sin `main()`, con su complejidad. |

### 2.2 Prompt Estructurado
```text
CONTEXTO: Programo en C11 y compilo con gcc -std=c11 -Wall -Wextra -Werror, así que
cualquier advertencia del compilador rompe la compilación. Solo puedo usar la
biblioteca estándar. Mi archivo se enlaza con un harness externo que ya tiene su
propio main(), por lo tanto mi código no debe declarar main().
El contrato está en api_sesion34.h y no lo puedo cambiar:

    int marco_alineado(int locales, int callee_saved);
    const char *epilogo(void);

ROL: Actúa como ingeniero de compiladores que escribe el prólogo y el epílogo de
las funciones en un backend x86-64 con la ABI System V.

ESPECIFICACIÓN:
1. El prólogo es pushq %rbp, movq %rsp, %rbp, un pushq por cada registro
   callee-saved y al final subq $N, %rsp. Cada pushq mueve %rsp 8 bytes.
2. marco_alineado recibe cuántos bytes ocupan las variables locales y cuántos
   registros callee-saved se empujaron, y devuelve la N mínima que cubre las
   locales y deja %rsp alineado a 16 bytes, listo para llamar a printf.
3. Si locales o callee_saved son negativos, devuelve -1.
4. epilogo devuelve exactamente la cadena "leave; ret", sin texto adicional.

OUTPUT: Devuelve únicamente el bloque de código C con los #include necesarios y sin
main(), seguido de la complejidad de cada función.
```

---

## 3. Código Devuelto por el Modelo
Este código lo escribió Claude (Anthropic) el 4 de diciembre de 2026, en la misma sesión en que escribió la versión de la Fase 1. El prompt de la sección 2.2 documenta la especificación, pero no se envió en una consulta aparte. Claude dejó a propósito casos sin cubrir que el harness no prueba, para compararlos en la auditoría.

```c
#include "api_sesion34.h"

/* Calcula N para "subq $N, %rsp".
 * Al entrar, call empujo la direccion de retorno (8 bytes) y el prologo
 * empujo %rbp (8 bytes): con eso %rsp queda alineado a 16. Cada registro
 * callee-saved empujado despues mueve %rsp otros 8 bytes. Las locales se
 * redondean a multiplos de 8 (ranuras de 8 bytes) y, si la suma con los
 * registros empujados no es multiplo de 16, se agregan 8 bytes de relleno. */
int marco_alineado(int locales, int callee_saved) {
    if (locales < 0 || callee_saved < 0) {
        return -1;
    }

    int n = (locales + 7) & ~7;              /* locales en multiplos de 8 */
    if ((8 * callee_saved + n) % 16 != 0) {
        n += 8;                              /* relleno para alinear a 16 */
    }
    return n;
}

/* Epilogo compacto: leave equivale a "movq %rbp, %rsp; popq %rbp"
 * y ret regresa al llamador. */
const char *epilogo(void) {
    return "leave; ret";
}

/* Complejidad:
 * marco_alineado: O(1).
 * epilogo: O(1). */
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Preservación de registros Callee-Saved

### Salida del harness
Celda `gcc -std=c11 -Wall -Wextra -Werror harness_sesion34_c.c artesano_sesion34_c.c`:
```text
=== AUDITORIA SESION 34 - Configuracion de punteros RBP y RSP ===
Caso                               esperado:              obtenido:              resultado
[ 1] marco_alineado(0, 0)               esperado: 0            obtenido: 0            OK
[ 2] marco_alineado(8, 0)               esperado: 16           obtenido: 16           OK
[ 3] marco_alineado(24, 0)              esperado: 32           obtenido: 32           OK
[ 4] marco_alineado(8, 1)               esperado: 8            obtenido: 8            OK
[ 5] marco_alineado(-1, 0)              esperado: -1           obtenido: -1           OK
[ 6] epilogo()                          esperado: leave; ret   obtenido: leave; ret   OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion34.md
```

La celda con `ia_sesion34_c.c` dio exactamente la misma salida, línea por línea, y las dos compilaron sin advertencias.

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

Las casillas son de la versión `artesano`. La versión `ia` hace sus cuentas en `int` y regresa N negativo con locales cerca de `INT_MAX`, como explico en el reporte.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> Las dos versiones y las pruebas extra las hizo Claude (Anthropic). Los resultados que siguen son de corridas reales con gcc. Para no confundirlas, les digo versión `artesano` y versión `ia`, como sus archivos.
>
> Las dos cumplen los seis casos y compilan también con `-O2 -Wconversion -Wshadow`. La cuenta de `ia` es distinta (redondea las locales a 8 y suma 8 si hace falta), pero es equivalente. En nueve casos extra, casi todos con registros callee-saved, dieron lo mismo: `(0, 1)` dio 8, `(0, 2)` dio 0, `(16, 1)` dio 24, `(40, 3)` dio 40 y `(100, 5)` dio 104. En todos, N cubre las locales y `N + 8k` queda en múltiplo de 16.
>
> El caso borde que no cubre `ia` es el desbordamiento, porque hace todas las cuentas en `int`. Con `(2147483640, 0)` se desborda al sumar el relleno de 8, y con `(2147483647, 0)` desde `locales + 7`. Los dos dieron -2147483648. Un N negativo en `subq $N, %rsp` sube `%rsp` en lugar de bajarlo, y las locales quedan encima del `%rbp` guardado y de la dirección de regreso. La versión `artesano` calcula en `long long` y regresa -1, porque 2147483648 ya no cabe en el inmediato de 32 bits de `subq`. El N más grande que se probó y sí cabe salió igual en las dos: `(2147483632, 1)` dio 2147483640.
>
> `8 * callee_saved` también se desborda en `ia`. Con `(100, 268435456)` y `(0, 2147483647)` dio 112 y 8, igual que `artesano`, pero por suerte: el desbordamiento da la vuelta módulo 2^32 y el residuo módulo 16 no cambia. Sigue siendo comportamiento indefinido. Al compilarla con `-fsanitize=signed-integer-overflow -fsanitize-undefined-trap-on-error`, el programa se detiene con *Illegal instruction* en esos dos casos y en los dos anteriores.
>
> También se probó una variante de `artesano` escrita a propósito sin la revisión de `callee_saved < 0`. Pasa los seis casos del harness, pero con `(0, -1)` y `(8, -1)` regresa 8, y el contrato dice que un número negativo de registros se rechaza con -1. El harness no lo detecta porque su único negativo es `(-1, 0)`. Las dos versiones entregadas sí revisan los dos parámetros.
>
> Hay cosas que el contrato no ve. En System V solo hay cinco callee-saved que se empujan después de `%rbp` (`%rbx` y `%r12` a `%r15`), y las dos versiones aceptan `k = 2147483647`. Además, `leave; ret` solo alcanza cuando k es 0. `leave` copia `%rbp` a `%rsp` y se salta los registros empujados después de `%rbp`, así que nunca los restaura: el segundo punto de falla. Con k mayor a 0, antes del `leave` hay que poner `leaq -8k(%rbp), %rsp` y los `popq` en orden inverso.

---
**Firma digital:** OscardMQ
