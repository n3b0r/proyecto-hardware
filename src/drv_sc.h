/* *****************************************************************************
 * Driver de secciones criticas (drv_sc), independiente del hardware
 *
 * Gestiona las secciones criticas del programa llevando la cuenta de las
 * entradas que hay abiertas (anidamiento):
 *   - drv_sc_entrar() deshabilita las IRQ; si es la primera entrada guarda
 *     como estaban, y en cualquier caso suma una entrada.
 *   - drv_sc_salir() resta una entrada; solo la ultima salida restaura las
 *     IRQ, exactamente como estaban antes de la primera entrada (si ya estaban
 *     deshabilitadas, siguen asi).
 *   - Una salida sin entrada abierta no hace nada: el contador nunca baja de
 *     0 y no se habilitan IRQ por error.
 *
 *     drv_sc_entrar();
 *     ... lo minimo imprescindible ...
 *     drv_sc_salir();
 */
#ifndef DRV_SC_H
#define DRV_SC_H

#include <stdint.h>
#include <stdbool.h>

#include "config.h"      // activa DRV_SC_TEST en MODO_TESTS

/** Abre una seccion critica: deshabilita las IRQ y cuenta la entrada. */
void drv_sc_entrar(void);

/** Cierra una seccion critica; la ultima en salir restaura las IRQ. */
void drv_sc_salir(void);

/** Numero de secciones criticas abiertas (0 = ninguna). */
uint32_t drv_sc_anidamiento(void);

#ifdef DRV_SC_TEST
/** 0 si todo OK o mascara de bits con los chequeos fallidos (ver drv_sc_test.c). */
uint32_t drv_sc_test(void);
#endif

#endif
