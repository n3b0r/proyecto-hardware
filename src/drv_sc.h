/* *****************************************************************************
 * Driver de secciones criticas (drv_sc), independiente del hardware
 *
 * Para que los modulos de runtime y servicios no dependan directamente de un
 * HAL. Igual que hal_sc: drv_sc_entrar() deshabilita las IRQ y devuelve como
 * estaban; drv_sc_salir() las deja exactamente igual que al entrar.
 *
 *     uint32_t estado = drv_sc_entrar();
 *     ... lo minimo imprescindible ...
 *     drv_sc_salir(estado);
 */
#ifndef DRV_SC_H
#define DRV_SC_H

#include <stdint.h>

/** Deshabilita las IRQ y devuelve como estaban antes. */
uint32_t drv_sc_entrar(void);

/** Deja las IRQ como estaban al entrar (estado devuelto por drv_sc_entrar). */
void drv_sc_salir(uint32_t estado);

#endif
