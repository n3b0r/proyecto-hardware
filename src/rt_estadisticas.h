/* *****************************************************************************
 * Estadisticas de depuracion del runtime (RF5)
 *
 * Solo se compilan con RT_ESTADISTICAS (config.h: en todo salvo Release). Sin
 * el, las funciones son macros vacias: en Release no queda nada.
 *
 * rt_GE las alimenta en cada vuelta del lanzador:
 *   - Por tipo de evento: veces que se trata, tiempo en la cola (de encolar a
 *     empezar a tratarlo: latencia, p.e. de una pulsacion hasta que la ve el
 *     juego) y tiempo de tratamiento (lo que tardan sus tareas: las mas
 *     costosas para el paso 6). Minimo, maximo y total (media = total / veces).
 *   - Maximo de eventos pendientes en la cola al sacar uno.
 *   - Tiempo con la CPU en espera (WFI) en la ventana: despierto = total - espera.
 * Medir anyade unas llamadas a drv_tiempo por evento: los tiempos de Release
 * seran algo menores.
 *
 * Consulta desde el debugger (Watch, se puede refrescar sin parar):
 *   rt_estadisticas         ventana actual
 *   rt_estadisticas_ultimo  ultima ventana cerrada (p.e. la ultima carrera);
 *                           breakpoint en rt_estadisticas_cerrar para verla al acabar
 */
#ifndef RT_ESTADISTICAS_H
#define RT_ESTADISTICAS_H

#include <stdint.h>
#include "rt_evento_t.h"
#include "drv_tiempo.h"

#include "config.h"      // define RT_ESTADISTICAS salvo en Release

#ifdef RT_ESTADISTICAS

typedef struct {
	uint32_t    veces;            // eventos tratados (si es 0, los minimos valen 0xFFFFFFFF)
	uint32_t    cola_min_us;      // en la cola: de encolar a empezar a tratarlo
	uint32_t    cola_max_us;
	Tiempo_us_t cola_total_us;
	uint32_t    trato_min_us;     // tratamiento: svc_GE_despachar (todas sus tareas)
	uint32_t    trato_max_us;
	Tiempo_us_t trato_total_us;
} RT_ESTADISTICAS_EVENTO_T;

typedef struct {
	RT_ESTADISTICAS_EVENTO_T ev[EVENT_TYPES];   // por ID de evento
	uint32_t    pendientes_max;   // eventos en la cola al sacar uno (incluido), maximo
	Tiempo_us_t inicio_us;        // inicio de la ventana
	Tiempo_us_t total_us;         // duracion de la ventana hasta la ultima espera
	Tiempo_us_t espera_us;        // CPU en espera (WFI); despierto = total - espera
} RT_ESTADISTICAS_T;

extern RT_ESTADISTICAS_T rt_estadisticas;
extern RT_ESTADISTICAS_T rt_estadisticas_ultimo;

/** Empieza una ventana nueva (borra rt_estadisticas). */
void rt_estadisticas_reiniciar(void);

/** Copia la ventana actual en rt_estadisticas_ultimo y empieza otra. */
void rt_estadisticas_cerrar(void);

/** rt_GE: antes y despues de tratar un evento sacado de la cola. */
void rt_estadisticas_evento_inicio(EVENTO_T ID_evento, Tiempo_us_t TS, uint32_t pendientes);
void rt_estadisticas_evento_fin(void);

/** rt_GE: antes y despues de poner la CPU en espera. */
void rt_estadisticas_espera_inicio(void);
void rt_estadisticas_espera_fin(void);

#else
#define rt_estadisticas_reiniciar()                ((void)0)
#define rt_estadisticas_cerrar()                   ((void)0)
#define rt_estadisticas_evento_inicio(id, ts, n)   ((void)0)
#define rt_estadisticas_evento_fin()               ((void)0)
#define rt_estadisticas_espera_inicio()            ((void)0)
#define rt_estadisticas_espera_fin()               ((void)0)
#endif

#endif
