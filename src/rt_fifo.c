/* *****************************************************************************
 * Cola de eventos (rt_FIFO)
 *
 * Cola circular con dos indices acotados (0..FIFO_TAMANO-1) y un contador:
 *   s_escritura  = posicion donde se escribe el siguiente evento (encolar)
 *   s_lectura    = posicion del siguiente evento a extraer (solo extraer)
 *   s_pendientes = eventos en la cola (0..FIFO_TAMANO): encolar suma, extraer resta
 * Ninguno crece sin limite, asi que no pueden desbordarse.
 *
 * Condiciones de carrera (paso 7):
 *  - encolar se llama desde las RSI (modo IRQ) y desde el programa (p.e. el
 *    servicio de alarmas): una RSI puede entrar a mitad de un encolar.
 *  - extraer se llama desde el programa y una RSI puede encolar a mitad.
 * Lo compartido es s_escritura, s_pendientes y las estadisticas. Solo esas
 * actualizaciones van en seccion critica, para que la ventana sea minima:
 *  - encolar: comprobar si cabe, reservar la posicion, avanzar s_escritura,
 *    contar el evento. La copia del evento se hace fuera, en la posicion ya
 *    reservada: nadie mas la puede usar y el lanzador no lee hasta que este
 *    encolar termine (corre en el mismo hilo o queda parado bajo la RSI).
 *  - extraer: solo el s_pendientes--. La lectura del evento y s_lectura son
 *    solo del lanzador, y una RSI nunca escribe en una posicion pendiente.
 */
#include "rt_fifo.h"
#include "svc_diagnostico.h"
#include "drv_sc.h"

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
	Tiempo_us_t TS;
	uint32_t    pos;
	uint32_t    estado_irq;

	if (ID_evento == ev_VOID || ID_evento >= EVENT_TYPES) return;

	TS = drv_tiempo_actual_us();

	/* Seccion critica: reservar la posicion y contar el evento */
	estado_irq = drv_sc_entrar();
	if (s_pendientes >= FIFO_TAMANO){
		drv_sc_salir(estado_irq);
		overflow();
		return;                       /* solo se llega aqui en los tests */
	}
	pos = s_escritura;
	s_escritura = (pos + 1u) % FIFO_TAMANO;
	s_pendientes++;
	s_estadisticas[ID_evento]++;
	s_estadisticas[ev_VOID]++;
	drv_sc_salir(estado_irq);

	/* La posicion ya es de este encolar: se rellena fuera de la seccion critica */
	s_cola[pos].ID_EVENTO = (EVENTO_T)ID_evento;
	s_cola[pos].auxData   = auxData;
	s_cola[pos].TS        = TS;
}

uint8_t rt_FIFO_extraer(EVENTO_T *ID_evento, uint32_t *auxData, Tiempo_us_t *TS){
	uint32_t pendientes;
	uint32_t estado_irq;

	if (s_pendientes == 0){           /* una RSI solo puede aumentarlo */
		return 0;
	}

	*ID_evento = s_cola[s_lectura].ID_EVENTO;
	*auxData   = s_cola[s_lectura].auxData;
	*TS        = s_cola[s_lectura].TS;
	s_lectura = (s_lectura + 1u) % FIFO_TAMANO;

	/* Seccion critica: solo la resta del contador compartido */
	estado_irq = drv_sc_entrar();
	pendientes = s_pendientes;
	s_pendientes = pendientes - 1u;
	drv_sc_salir(estado_irq);

	return (uint8_t)pendientes;
}

uint32_t rt_FIFO_estadisticas(EVENTO_T ID_evento){
	if ((uint32_t)ID_evento >= EVENT_TYPES) return 0;
	return s_estadisticas[ID_evento];
}

bool rt_FIFO_hubo_overflow(void){
	return s_overflow;
}
