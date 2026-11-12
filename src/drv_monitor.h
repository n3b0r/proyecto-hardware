/* *****************************************************************************
 * Driver de monitores: pines de salida para observar el sistema con el
 * analizador o el simulador. Los IDs validos son 1..MONITOR_NUMBER (board.h).
 * Los modulos no lo usan directamente: piden canales a svc_DIAGNOSTICO.
 */
#ifndef DRV_MONITOR_H
#define DRV_MONITOR_H

#include <stdint.h>

/**
 * Configura los pines de los monitores como salida y los pone a 0.
 * Devuelve el numero de monitores de la placa. Requiere hal_gpio_iniciar() antes.
 */
uint32_t drv_monitor_iniciar(void);

/** Pone a 1 el monitor id. Si id no es valido no hace nada. */
void drv_monitor_marcar(uint32_t id);

/** Pone a 0 el monitor id. Si id no es valido no hace nada. */
void drv_monitor_desmarcar(uint32_t id);

#endif
