/* *****************************************************************************
 * HAL de secciones criticas (hal_sc)
 *
 * Deshabilita todas las interrupciones mientras se ejecuta un trozo de codigo
 * que no puede ser interrumpido (alimentar el watchdog, actualizar los indices
 * de la cola de eventos...).
 *
 * hal_sc_entrar() devuelve el estado de las IRQ antes de deshabilitarlas y
 * hal_sc_salir() deja ese mismo estado: si al entrar ya estaban deshabilitadas
 * (por ejemplo, desde una RSI o desde otra seccion critica) siguen
 * deshabilitadas al salir. Por eso se pueden anidar y llamar desde una RSI.
 *
 * Uso:
 *     uint32_t estado = hal_sc_entrar();
 *     ... codigo que no se puede interrumpir (lo mas corto posible) ...
 *     hal_sc_salir(estado);
 */
#ifndef HAL_SC_H
#define HAL_SC_H

#include <stdint.h>

/** Deshabilita las IRQ y devuelve como estaban antes. */
uint32_t hal_sc_entrar(void);

/** Deja las IRQ como estaban al entrar (estado devuelto por hal_sc_entrar). */
void hal_sc_salir(uint32_t estado);

#endif
