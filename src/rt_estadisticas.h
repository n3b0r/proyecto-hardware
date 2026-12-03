/* *****************************************************************************
 * Estadisticas de depuracion del runtime (RF5)
 *
 * Solo se compilan con RT_ESTADISTICAS (config.h: en todo salvo Release). Sin
 * el, las funciones son macros vacias: en Release no queda nada.
 *
 * rt_GE las alimenta desde el arranque:
 *   - Por tipo de evento: veces y tiempo en la cola (de encolar a tratarlo),
 *     maximo y total (media = total / veces). Para ev_pulsar es lo que tarda
 *     el juego en ver una pulsacion.
 *   - Maximo de eventos pendientes en la cola al sacar uno.
 *   - Tiempo con la CPU en espera (WFI): despierto = total - espera.
 *
 * Se consultan en el Watch del debugger (rt_estadisticas), sin parar o con un
 * breakpoint al acabar la partida.
 */
#ifndef RT_ESTADISTICAS_H
#define RT_ESTADISTICAS_H

#include <stdint.h>
#include "rt_evento_t.h"
#include "drv_tiempo.h"

#include "config.h"      // define RT_ESTADISTICAS salvo en Release

#ifdef RT_ESTADISTICAS

typedef struct {
	uint32_t    veces;            // eventos tratados
	Tiempo_us_t cola_max_us;      // tiempo en la cola: de encolar a tratarlo
	Tiempo_us_t cola_total_us;
} RT_ESTADISTICAS_EVENTO_T;

typedef struct {
	RT_ESTADISTICAS_EVENTO_T ev[EVENT_TYPES];   // por ID de evento
	uint32_t    pendientes_max;   // eventos en la cola al sacar uno (incluido)
	Tiempo_us_t total_us;         // desde el arranque hasta la ultima espera
	Tiempo_us_t espera_us;        // CPU en espera (WFI)
} RT_ESTADISTICAS_T;

extern RT_ESTADISTICAS_T rt_estadisticas;

/** rt_GE: al sacar un evento de la cola, antes de tratarlo. */
void rt_estadisticas_evento(EVENTO_T ID_evento, Tiempo_us_t TS, uint32_t pendientes);

/** rt_GE: antes y despues de poner la CPU en espera. */
void rt_estadisticas_espera_inicio(void);
void rt_estadisticas_espera_fin(void);

#ifdef RT_ESTADISTICAS_TEST
/** 0 si todo OK o mascara de bits con los chequeos fallidos (ver rt_estadisticas_test.c). */
uint32_t rt_estadisticas_test(void);
#endif

#else
#define rt_estadisticas_evento(id, ts, n)   ((void)0)
#define rt_estadisticas_espera_inicio()     ((void)0)
#define rt_estadisticas_espera_fin()        ((void)0)
#endif

#endif
