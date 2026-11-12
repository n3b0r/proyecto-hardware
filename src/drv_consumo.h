/*********
 * Driver de consumo: modos de espera (idle) y dormir de la CPU.
 * Reserva un canal de svc_DIAGNOSTICO que esta a 1 mientras la CPU esta
 * despierta y a 0 mientras espera o duerme.
 */
#ifndef DRV_CONSUMO_H
#define DRV_CONSUMO_H

#include <stdint.h>

/**
 * Primero haber llamado antes a svc_DIAGNOSTICO_iniciar().
 */
void drv_consumo_iniciar(void);

/*
 * Pone la CPU en modo espera hasta la proxima interupcion.
 */
void drv_consumo_esperar(void);

/*
 * Pone la CPU en modo dormir hasta la proxima interupcion
*/
void drv_consumo_dormir(void);

#endif
