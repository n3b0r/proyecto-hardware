/* *****************************************************************************
 * HAL de secciones criticas (hal_sc): operacion basica de cada placa
 *
 * hal_sc_entrar() deshabilita las interrupciones y devuelve como estaban
 * antes; hal_sc_salir() las deja exactamente como indica ese estado.
 * El valor del estado depende de la placa (mascara del VIC en el LPC,
 * PRIMASK en el nRF): solo se guarda y se devuelve, no se interpreta.
 *
 * No lleva la cuenta de entradas: las secciones criticas del programa se
 * hacen con drv_sc, que es quien gestiona el anidamiento.
 */
#ifndef HAL_SC_H
#define HAL_SC_H

#include <stdint.h>

/** Deshabilita las IRQ y devuelve como estaban antes. */
uint32_t hal_sc_entrar(void);

/** Deja las IRQ como indica estado (el devuelto por hal_sc_entrar). */
void hal_sc_salir(uint32_t estado);

#endif
