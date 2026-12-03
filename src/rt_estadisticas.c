/* *****************************************************************************
 * Estadisticas de depuracion del runtime (RF5)
 */
#include "rt_estadisticas.h"

#ifdef RT_ESTADISTICAS

RT_ESTADISTICAS_T rt_estadisticas;      // global (no static) para verla en el Watch

static Tiempo_us_t s_t_espera;          // cuando empezo la espera

void rt_estadisticas_evento(EVENTO_T ID_evento, Tiempo_us_t TS, uint32_t pendientes){
	RT_ESTADISTICAS_EVENTO_T *e = &rt_estadisticas.ev[ID_evento];   // rt_FIFO ya valida el ID
	Tiempo_us_t cola = drv_tiempo_actual_us() - TS;

	e->veces++;
	e->cola_total_us += cola;
	if (cola > e->cola_max_us) e->cola_max_us = cola;
	if (pendientes > rt_estadisticas.pendientes_max) rt_estadisticas.pendientes_max = pendientes;
}

void rt_estadisticas_espera_inicio(void){
	s_t_espera = drv_tiempo_actual_us();
}

void rt_estadisticas_espera_fin(void){
	Tiempo_us_t t = drv_tiempo_actual_us();
	rt_estadisticas.espera_us += t - s_t_espera;
	rt_estadisticas.total_us   = t;
}

#else
/* Sin RT_ESTADISTICAS (Release) este fichero queda vacio: evita el aviso de unidad vacia */
typedef int rt_estadisticas_vacio_t;
#endif
