/* *****************************************************************************
 * Driver de consumo: modos de bajo consumo de la CPU (independiente del HW).
 * Reserva un canal de svc_DIAGNOSTICO que esta a 1 mientras la CPU esta
 * despierta y a 0 mientras espera o duerme, para medirlo con los monitores.
 */
#ifndef DRV_CONSUMO_H
#define DRV_CONSUMO_H

#include <stdint.h>

/**
 * Prepara el hardware de bajo consumo, reserva su canal de diagnostico y lo
 * pone a 1 (CPU despierta). Requiere svc_DIAGNOSTICO_iniciar() antes.
 */
void drv_consumo_iniciar(void);

/**
 * Modo espera (idle): para la CPU hasta la proxima interrupcion. Los
 * perifericos siguen funcionando y la ejecucion continua donde estaba.
 */
void drv_consumo_esperar(void);

/**
 * Modo dormir (power-down / system off): para tambien los perifericos.
 * Solo se sale con un boton (interrupcion externa) y el sistema se
 * reinicia, asi que no retorna.
 */
void drv_consumo_dormir(void);

#endif
