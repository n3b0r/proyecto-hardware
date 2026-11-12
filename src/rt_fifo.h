/* ******************
 * Cola de eventos FIFO circular de 32 posiciones.
 *
 * TEST AUTOMATICO: descomentar la linea de RT_FIFO_TEST para compilar el test.
 * En ese modo el overflow no bloquea (se anota y se sale) y main ejecuta
 * rt_FIFO_test() en lugar del parpadeo. Para entregar, dejarla comentada.
 */

#ifndef RT_FIFO_H
#define RT_FIFO_H

#include <stdint.h>

#include "rt_evento_t.h"
#include "drv_tiempo.h"     /* Tiempo_us_t */

//#define RT_FIFO_TEST 

/**
 * Vacia la cola y las estadisticas.
 * El overflow se senyala en el canal de error de svc_DIAGNOSTICO,
 * que debe estar iniciado antes.
 */
void rt_FIFO_inicializar(void);

/**
 * Encola un evento anadiendo la marca de tiempo (us )
 */
void rt_FIFO_encolar(uint32_t ID_evento, uint32_t auxData);

/**
 * Extrae el siguiente evento sin tratar.
 */
uint8_t rt_FIFO_extraer(EVENTO_T *ID_evento, uint32_t *auxData, Tiempo_us_t *TS);

/** Veces que se ha encolado ID_evento (ev_VOID devuelve el total). */
uint32_t rt_FIFO_estadisticas(EVENTO_T ID_evento);

#ifdef RT_FIFO_TEST
/** 1 si ha habido overflow desde la ultima inicializacion. */
uint32_t rt_FIFO_hubo_overflow(void);

/**
 * Test automatico (modo circular y overflow). Devuelve 0 si todo OK;
 * si no, una mascara de bits con los chequeos fallidos (ver rt_fifo_test.c).
 */
uint32_t rt_FIFO_test(void);
#endif

#endif /* RT_FIFO_H */
