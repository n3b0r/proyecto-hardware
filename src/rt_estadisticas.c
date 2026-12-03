/* *****************************************************************************
 * Estadisticas de depuracion del runtime (RF5)
 *
 * Todo lo de un evento (cola y tratamiento) se anota al acabar de tratarlo, en
 * la ventana que este abierta entonces: si su tarea cierra o reinicia la
 * ventana (p.e. al acabar una carrera), el evento cuenta entero en la nueva.
 */
#include "rt_estadisticas.h"

#ifdef RT_ESTADISTICAS

RT_ESTADISTICAS_T rt_estadisticas;
RT_ESTADISTICAS_T rt_estadisticas_ultimo;

static EVENTO_T    s_ev = ev_VOID;      // evento en tratamiento
static Tiempo_us_t s_ts;                // cuando se encolo
static Tiempo_us_t s_t_inicio;          // cuando se empezo a tratar
static uint32_t    s_pendientes;
static Tiempo_us_t s_t_espera;          // cuando empezo la espera

static void anotar(uint32_t *min_us, uint32_t *max_us, Tiempo_us_t *total_us, Tiempo_us_t us){
	uint32_t us32 = (us > 0xFFFFFFFFu) ? 0xFFFFFFFFu : (uint32_t)us;
	if (us32 < *min_us) *min_us = us32;
	if (us32 > *max_us) *max_us = us32;
	*total_us += us;
}

void rt_estadisticas_reiniciar(void){
	static const RT_ESTADISTICAS_EVENTO_T vacio = { 0, 0xFFFFFFFFu, 0, 0, 0xFFFFFFFFu, 0, 0 };
	uint32_t i;

	for (i = 0; i < EVENT_TYPES; i++) rt_estadisticas.ev[i] = vacio;
	rt_estadisticas.pendientes_max = 0;
	rt_estadisticas.inicio_us      = drv_tiempo_actual_us();
	rt_estadisticas.total_us       = 0;
	rt_estadisticas.espera_us      = 0;
}

void rt_estadisticas_cerrar(void){
	rt_estadisticas.total_us = drv_tiempo_actual_us() - rt_estadisticas.inicio_us;
	rt_estadisticas_ultimo = rt_estadisticas;     // breakpoint aqui: ventana recien cerrada
	rt_estadisticas_reiniciar();
}

void rt_estadisticas_evento_inicio(EVENTO_T ID_evento, Tiempo_us_t TS, uint32_t pendientes){
	s_t_inicio   = drv_tiempo_actual_us();
	s_ev         = ID_evento;
	s_ts         = TS;
	s_pendientes = pendientes;
}

void rt_estadisticas_evento_fin(void){
	Tiempo_us_t t = drv_tiempo_actual_us();
	RT_ESTADISTICAS_EVENTO_T *e;

	if (s_ev >= EVENT_TYPES) return;
	e = &rt_estadisticas.ev[s_ev];
	e->veces++;
	anotar(&e->cola_min_us, &e->cola_max_us, &e->cola_total_us,
	       (s_t_inicio > s_ts) ? s_t_inicio - s_ts : 0);
	anotar(&e->trato_min_us, &e->trato_max_us, &e->trato_total_us, t - s_t_inicio);
	if (s_pendientes > rt_estadisticas.pendientes_max) rt_estadisticas.pendientes_max = s_pendientes;
}

void rt_estadisticas_espera_inicio(void){
	s_t_espera = drv_tiempo_actual_us();
}

void rt_estadisticas_espera_fin(void){
	Tiempo_us_t t = drv_tiempo_actual_us();
	rt_estadisticas.espera_us += t - s_t_espera;
	rt_estadisticas.total_us   = t - rt_estadisticas.inicio_us;   // para verlo en vivo
}

#else
/* Sin RT_ESTADISTICAS (Release) este fichero queda vacio: evita el aviso de unidad vacia */
typedef int rt_estadisticas_vacio_t;
#endif
