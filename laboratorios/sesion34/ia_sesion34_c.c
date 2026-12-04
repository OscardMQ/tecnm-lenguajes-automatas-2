/* ia_sesion34_c.c - Fase 2: El Cientifico
 *
 * Pega aqui el codigo que te devolvio la IA, con la MISMA firma
 * que declara api_sesion34.h. No puede traer main().
 */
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
