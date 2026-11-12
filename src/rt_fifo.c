/* *******************
 *
 * Cola circular con dos contadores
 * s_escritos= eventos encolados
 * s_tratados= eventos extraidos
 *
 * Posicion= contador % FIFO_TAMANO
 * pendientes= s_escritos - s_tratados
 * 
 */
#include "rt_fifo.h"
#include "svc_diagnostico.h"

#define FIFO_TAMANO 32u

typedef struct {
	EVENTO_T    ID_EVENTO;
	uint32_t    auxData;
	Tiempo_us_t TS;
} EVENTO;

static EVENTO s_cola[FIFO_TAMANO];
static volatile uint32_t s_escritos = 0;
static volatile uint32_t s_tratados = 0;
static uint32_t s_estadisticas[EVENT_TYPES];

#ifdef RT_FIFO_TEST
static volatile uint32_t s_overflow = 0;
#endif

void rt_FIFO_inicializar(void){
	uint32_t i;

	s_escritos = 0;
	s_tratados = 0;
#ifdef RT_FIFO_TEST
	s_overflow = 0;
#endif

	for (i = 0; i < EVENT_TYPES; i++) s_estadisticas[i] = 0;
	for (i = 0; i < FIFO_TAMANO; i++){
		s_cola[i].ID_EVENTO = ev_VOID;
		s_cola[i].auxData   = 0;
		s_cola[i].TS        = 0;
	}
}

void rt_FIFO_encolar(uint32_t ID_evento, uint32_t auxData){
	uint32_t pos;

	if (ID_evento == ev_VOID || ID_evento >= EVENT_TYPES) return;

	if ((s_escritos - s_tratados) >= FIFO_TAMANO){
		/* overflow */
#ifdef RT_FIFO_TEST
		s_overflow = 1;
		return;
#else
		svc_DIAGNOSTICO_error();
		while (1) { /* parada por overflow */ }
#endif
	}

	pos = s_escritos % FIFO_TAMANO;
	s_cola[pos].ID_EVENTO = (EVENTO_T)ID_evento;
	s_cola[pos].auxData   = auxData;
	s_cola[pos].TS        = drv_tiempo_actual_us();

	s_estadisticas[ID_evento]++;
	s_estadisticas[ev_VOID]++;
	s_escritos++;
}

uint8_t rt_FIFO_extraer(EVENTO_T *ID_evento, uint32_t *auxData, Tiempo_us_t *TS){
	uint32_t pendientes = s_escritos - s_tratados;
	uint32_t pos;

	if (pendientes == 0){
		return 0;
	}
	
	pos = s_tratados % FIFO_TAMANO;
	*ID_evento = s_cola[pos].ID_EVENTO;
	*auxData   = s_cola[pos].auxData;
	*TS        = s_cola[pos].TS;

	s_tratados++;
	return (uint8_t)pendientes;
}

uint32_t rt_FIFO_estadisticas(EVENTO_T ID_evento){
	if ((uint32_t)ID_evento >= EVENT_TYPES) return 0;
	return s_estadisticas[ID_evento];
}

#ifdef RT_FIFO_TEST
uint32_t rt_FIFO_hubo_overflow(void){
	return s_overflow;
}
#endif
