/* ia_sesion36_c.c - Fase 2: El Cientifico
 *
 * Pega aqui el codigo que te devolvio la IA, con la MISMA firma
 * que declara api_sesion36.h. No puede traer main().
 */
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
