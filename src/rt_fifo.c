/* *****************************************************************************
 * Cola de eventos (rt_FIFO)
 *
 * Cola circular con dos indices acotados (0..FIFO_TAMANO-1) y un contador:
 *   s_escritura  = posicion donde se escribe el siguiente evento (solo encolar)
 *   s_lectura    = posicion del siguiente evento a extraer (solo extraer)
 *   s_pendientes = eventos en la cola (0..FIFO_TAMANO): encolar suma, extraer resta
 * Ninguno crece sin limite, asi que no pueden desbordarse.
 *
 * Condicion de carrera (pendiente del paso 7): s_pendientes lo modifican las
 * RSI al encolar y el programa al extraer, y encolar puede llamarse a la vez
 * desde el programa y desde una RSI. Esas actualizaciones se protegeran con
 * secciones criticas.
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
static uint32_t          s_escritura = 0;
static uint32_t          s_lectura   = 0;
static volatile uint32_t s_pendientes = 0;
static uint32_t          s_estadisticas[EVENT_TYPES];
static volatile bool     s_overflow = false;

/* Cola llena: se anota siempre; fuera de los tests se senyala el error y se para */
static void overflow(void){
	s_overflow = true;
#ifndef RT_FIFO_TEST
	svc_DIAGNOSTICO_error();
	while (1) { /* parada por overflow */ }
#endif
}

void rt_FIFO_inicializar(void){
	uint32_t i;

	s_escritura  = 0;
	s_lectura    = 0;
	s_pendientes = 0;
	s_overflow   = false;

	for (i = 0; i < EVENT_TYPES; i++) s_estadisticas[i] = 0;
	for (i = 0; i < FIFO_TAMANO; i++){
		s_cola[i].ID_EVENTO = ev_VOID;
		s_cola[i].auxData   = 0;
		s_cola[i].TS        = 0;
	}
}

void rt_FIFO_encolar(uint32_t ID_evento, uint32_t auxData){
	if (ID_evento == ev_VOID || ID_evento >= EVENT_TYPES) return;

	if (s_pendientes >= FIFO_TAMANO){
		overflow();
		return;                       /* solo se llega aqui en los tests */
	}

	s_cola[s_escritura].ID_EVENTO = (EVENTO_T)ID_evento;
	s_cola[s_escritura].auxData   = auxData;
	s_cola[s_escritura].TS        = drv_tiempo_actual_us();
	s_escritura = (s_escritura + 1u) % FIFO_TAMANO;

	s_estadisticas[ID_evento]++;
	s_estadisticas[ev_VOID]++;
	s_pendientes++;
}

uint8_t rt_FIFO_extraer(EVENTO_T *ID_evento, uint32_t *auxData, Tiempo_us_t *TS){
	uint32_t pendientes = s_pendientes;

	if (pendientes == 0){
		return 0;
	}

	*ID_evento = s_cola[s_lectura].ID_EVENTO;
	*auxData   = s_cola[s_lectura].auxData;
	*TS        = s_cola[s_lectura].TS;
	s_lectura = (s_lectura + 1u) % FIFO_TAMANO;

	s_pendientes--;
	return (uint8_t)pendientes;
}

uint32_t rt_FIFO_estadisticas(EVENTO_T ID_evento){
	if ((uint32_t)ID_evento >= EVENT_TYPES) return 0;
	return s_estadisticas[ID_evento];
}

bool rt_FIFO_hubo_overflow(void){
	return s_overflow;
}
