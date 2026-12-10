# Bitácora de Requerimientos y Auditoría IA — Sesión 38
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Enlace y Creación de Binarios ELF  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Oscar Mauricio Matos Quintana  
**Matrícula:** 24390862  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Llamada a ensamblador as y enlazador gcc  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> `codigo_salida` es una sola operación: `retorno_main & 0xFF` deja solo los 8 bits más bajos, que es lo que el sistema guarda como código de salida. No usé `% 256`, porque en C el residuo de un negativo es negativo: `-1 % 256` da `-1` y no `255`.
>
> En `simbolos_sin_resolver` primero reviso que `tabla` no sea `NULL`. Después recorro el texto letra por letra buscando un `:` seguido de `U`. Encontrar `:U` no basta, porque en `a:Ux` también aparece y ese símbolo no termina en `:U`. Por eso reviso el carácter que sigue: solo cuento si es un espacio o el `\0` del final. Leer `tabla[i + 2]` es seguro, porque solo llego ahí si `tabla[i + 1]` es `U`, y entonces el texto todavía no se ha terminado.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C11 compilado con `gcc -std=c11 -Wall -Wextra -Werror`, solo biblioteca estándar. El archivo se enlaza con un harness externo que ya tiene `main()`. Contrato en `api_sesion38.h`: `int codigo_salida(int retorno_main)` e `int simbolos_sin_resolver(const char *tabla)`. |
| **Rol (R)** | Ingeniero de compiladores que revisa la etapa de enlace: lo que pasa entre el archivo `.o` y el ejecutable ELF. |
| **Especificación (E)** | Enlace: `codigo_salida` regresa el `$?` que vería el shell (`retorno & 0xFF`, con recorte de negativos y de valores mayores que 255); `simbolos_sin_resolver` cuenta los tokens de la tabla, separados por espacios, que terminan en `:U`. Una tabla vacía da 0 y un token que no termina en `:U` no se cuenta. |
| **Output (O)** | Solo el código, sin `main()`, con su complejidad. |

### 2.2 Prompt Estructurado
```text
CONTEXTO: Programo en C11 y compilo con gcc -std=c11 -Wall -Wextra -Werror, así que
cualquier advertencia del compilador rompe la compilación. Solo puedo usar la
biblioteca estándar. Mi archivo se enlaza con un harness externo que ya tiene su
propio main(), por lo tanto mi código no debe declarar main().
El contrato está en api_sesion38.h y no lo puedo cambiar:

    int codigo_salida(int retorno_main);
    int simbolos_sin_resolver(const char *tabla);

ROL: Actúa como ingeniero de compiladores que revisa la etapa de enlace: lo que
pasa entre el archivo .o y el ejecutable ELF.

ESPECIFICACIÓN:
1. codigo_salida recibe el valor que devuelve main y regresa el código de salida
   que vería el shell en $?, que es retorno & 0xFF. Los valores negativos y los
   mayores que 255 se recortan.
2. simbolos_sin_resolver recibe una tabla de símbolos como texto. Cada símbolo es
   un token separado por espacios y termina en :U (indefinido) o :T (definido).
3. simbolos_sin_resolver regresa cuántos símbolos terminan en :U. Una tabla vacía
   da 0, y un token que no termina en :U no se cuenta.

OUTPUT: Devuelve únicamente el bloque de código C con los #include necesarios y sin
main(), seguido de la complejidad de cada función. Contesta directo, sin usar
herramientas ni archivos.
```

---

## 3. Código Devuelto por el Modelo
Modelo consultado: Claude (Anthropic), 10 de diciembre de 2026, con el prompt de la sección 2.2, en una consulta aparte que no tenía el harness ni la versión de la Fase 1. El código va tal como lo devolvió. Reportó O(1) en tiempo y espacio para `codigo_salida`, y O(n) en tiempo y O(1) en espacio para `simbolos_sin_resolver`.

```c
#include <ctype.h>
#include <stddef.h>
#include "api_sesion38.h"

int codigo_salida(int retorno_main)
{
    /* Pasar el valor a unsigned está bien definido (módulo 2^N), así que el
       recorte de negativos no depende de cómo represente la plataforma un int con signo. */
    return (int)((unsigned int)retorno_main & 0xFFu);
}

int simbolos_sin_resolver(const char *tabla)
{
    int cuenta = 0;
    const char *p = tabla;

    if (tabla == NULL)
        return 0;

    while (*p != '\0') {
        while (*p != '\0' && isspace((unsigned char)*p))
            p++;
        const char *inicio = p;
        while (*p != '\0' && !isspace((unsigned char)*p))
            p++;
        if (p - inicio >= 2 && p[-2] == ':' && p[-1] == 'U')
            cuenta++;
    }
    return cuenta;
}
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Comprobación de código de salida ($?)

### Salida del harness
Celda `gcc -std=c11 -Wall -Wextra -Werror harness_sesion38_c.c artesano_sesion38_c.c`:
```text
=== AUDITORIA SESION 38 - Llamada a ensamblador as y enlazador gcc ===
Caso                               esperado:              obtenido:              resultado
[ 1] codigo_salida(42)                  esperado: 42           obtenido: 42           OK
[ 2] codigo_salida(256)                 esperado: 0            obtenido: 0            OK
[ 3] codigo_salida(-1)                  esperado: 255          obtenido: 255          OK
[ 4] simbolos_sin_resolver("printf:U malloc:U main:T") esperado: 2            obtenido: 2            OK
[ 5] simbolos_sin_resolver("")          esperado: 0            obtenido: 0            OK
[ 6] simbolos_sin_resolver("main:T")    esperado: 0            obtenido: 0            OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion38.md
```

La celda con `ia_sesion38_c.c` dio exactamente la misma salida, línea por línea, y las dos compilaron sin advertencias.

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> La IA cumplió los seis casos. Lo resolvió de otra forma: separa la tabla en tokens con dos ciclos, uno que salta los espacios y otro que avanza hasta el final del token, y al final revisa los dos últimos caracteres. En `codigo_salida` convierte a `unsigned` antes del `&`, para que el resultado no dependa de cómo se guardan los negativos. En la práctica da lo mismo, porque gcc usa complemento a dos.
>
> El harness solo prueba tres valores y tres tablas, así que se corrió un programa extra con las dos versiones:
>
> - `codigo_salida` dio lo mismo en las dos con 0, 255, 256, 257, 300, 1000, -1, -255, -256, -257, `INT_MAX` e `INT_MIN`. Por ejemplo, 300 da 44 y -257 da 255.
> - Las tablas `"a:Ux b:U"`, `"a:U   b:U"`, `"  a:U  "`, `":U"`, `"a:u"`, `"a:T:U"`, `"a:U:T"`, una tabla de 20000 símbolos y `NULL` dieron lo mismo en las dos.
> - La única diferencia fue el separador. El contrato dice que los tokens van separados por espacios, y la Fase 1 solo acepta el espacio. La IA acepta cualquier blanco con `isspace`. Con `"a:U\tb:U"` y con `"a:U\nb:U"`, la Fase 1 da 1 y la IA da 2.
>
> Esa diferencia importa en la práctica, porque `nm` escribe un símbolo por línea. Se compiló un programa con `malloc`, `free`, `puts` y una función `static`, y con `nm -P` se armó la tabla en el formato del laboratorio. Como se unieron las líneas con espacios, las dos versiones contaron 4 indefinidos, igual que `nm -u`. Si se le pasa la salida de `nm` sin cambiar los saltos de línea, la Fase 1 se queda corta. No lo cambié, porque el contrato habla de espacios, pero es lo primero que corregiría para usarla con `nm`.
>
> También se comprobó el código de salida: el `main` de ese programa devuelve 300 y el shell mostró `$?` igual a 44, lo mismo que regresa `codigo_salida(300)`. Esa prueba se hizo en Windows con Git Bash, donde el proceso guarda el número completo y es bash el que muestra el byte bajo. En Linux el recorte lo hace el sistema al terminar el proceso.
>
> El primer punto de falla de la diapositiva, `undefined reference to main`, es justo un símbolo que se queda como `U`. Los otros dos, la arquitectura de 32 bits y los permisos de ejecución, no se pueden ver desde estas funciones.

---
**Firma digital:** OscardMQ
