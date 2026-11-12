/* *****************************************************************************
 * Cola de eventos (rt_FIFO)
 *
 * Cola circular de FIFO_TAMANO (32) eventos. Cada evento guarda su ID, un
 * dato auxiliar y el instante en que se encolo (us). Los eventos se encolan
 * desde las RSI o desde el programa y los extrae el lanzador en el mismo orden.
 *
 * Overflow: si se intenta encolar con la cola llena se anota siempre, se
 * marca el canal de error de svc_DIAGNOSTICO y se para en un bucle infinito.
 * En MODO_TESTS (RT_FIFO_TEST, desde config.h) solo se anota y el evento se
 * descarta, para que el test pueda comprobarlo.
 */

#ifndef RT_FIFO_H
#define RT_FIFO_H

#include <stdint.h>
#include <stdbool.h>

#include "rt_evento_t.h"
#include "drv_tiempo.h"     /* Tiempo_us_t */

#include "config.h"      // activa RT_FIFO_TEST en MODO_TESTS

/**
 * Vacia la cola, las estadisticas y la marca de overflow.
 * svc_DIAGNOSTICO y drv_tiempo deben estar iniciados antes.
 */
void rt_FIFO_inicializar(void);

/**
 * Encola el evento ID_evento con su dato auxData y la marca de tiempo actual.
 * Ignora ev_VOID y los IDs fuera de rango. Con la cola llena: overflow.
 * Tiene la forma de callback que usan drv_tiempo y los demas modulos.
 */
void rt_FIFO_encolar(uint32_t ID_evento, uint32_t auxData);

/**
 * Saca el evento mas antiguo y lo devuelve en ID_evento, auxData y TS.
 * Devuelve cuantos eventos habia pendientes contando el extraido
 * (0 si la cola estaba vacia; en ese caso no toca los parametros).
 */
uint8_t rt_FIFO_extraer(EVENTO_T *ID_evento, uint32_t *auxData, Tiempo_us_t *TS);

/** Veces que se ha encolado ID_evento desde la inicializacion (ev_VOID: total). */
uint32_t rt_FIFO_estadisticas(EVENTO_T ID_evento);

/** true si ha habido overflow desde la ultima inicializacion. */
bool rt_FIFO_hubo_overflow(void);

#ifdef RT_FIFO_TEST
/**
 * Test automatico (modo circular y overflow). Devuelve 0 si todo OK;
 * si no, una mascara de bits con los chequeos fallidos (ver rt_fifo_test.c).
 */
uint32_t rt_FIFO_test(void);
#endif

#endif /* RT_FIFO_H */
