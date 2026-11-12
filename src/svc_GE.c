/* *****************************************************************************
 * Servicio del gestor de eventos (svc_GE)
 *
 * Tabla estatica de suscripciones: una fila por evento con hasta
 * rt_GE_MAX_SUSCRITOS tareas, siempre ordenadas por prioridad y compactadas
 * (las s_num_suscritos[ev] primeras posiciones son las validas).
 * Los IDs reservados son 1..s_ultimo_reservado.
 */
#include "svc_GE.h"
#include "svc_diagnostico.h"

typedef struct {
	svc_GE_callback_t f_callback;
	uint8_t           prioridad;
} SUSCRIPCION_T;

static SUSCRIPCION_T s_suscritos[EVENT_TYPES][rt_GE_MAX_SUSCRITOS];
static uint32_t      s_num_suscritos[EVENT_TYPES];
static uint32_t      s_ultimo_reservado = ev_VOID;

static bool          s_overflow = false;

/* Agotados los IDs o las suscripciones de un evento: se anota siempre;
 * fuera de los tests se senyala el error y se para */
static void overflow(void){
	s_overflow = true;
#ifndef SVC_GE_TEST
	svc_DIAGNOSTICO_error();
	while (1) { /* parada por overflow */ }
#endif
}

/* true si el ID esta entre los ya reservados */
static bool evento_reservado(EVENTO_T ID_evento){
	return (ID_evento != ev_VOID) && (ID_evento <= s_ultimo_reservado);
}

void svc_GE_iniciar(void){
	uint32_t ev;

	s_ultimo_reservado = ev_VOID;
	for (ev = 0; ev < EVENT_TYPES; ev++) s_num_suscritos[ev] = 0;
	s_overflow = false;
}

EVENTO_T svc_GE_reservar_ID(void){
	if (s_ultimo_reservado >= EVENTOS_MAX){
		overflow();
		return ev_VOID;
	}
	s_ultimo_reservado++;
	return (EVENTO_T)s_ultimo_reservado;
}

bool svc_GE_suscribir(EVENTO_T ID_evento, uint8_t prioridad, svc_GE_callback_t f_callback){
	SUSCRIPCION_T *fila;
	uint32_t n, i, pos;

	if (!evento_reservado(ID_evento) || f_callback == 0) return false;

	fila = s_suscritos[ID_evento];
	n = s_num_suscritos[ID_evento];

	for (i = 0; i < n; i++){
		if (fila[i].f_callback == f_callback) return true;   // ya suscrita
	}
	if (n >= rt_GE_MAX_SUSCRITOS){
		overflow();
		return false;
	}

	/* posicion: detras de todas las de prioridad igual o mas alta (numero <=) */
	pos = 0;
	while (pos < n && fila[pos].prioridad <= prioridad) pos++;

	/* abrir hueco desplazando las de menos prioridad */
	for (i = n; i > pos; i--) fila[i] = fila[i - 1];

	fila[pos].f_callback = f_callback;
	fila[pos].prioridad  = prioridad;
	s_num_suscritos[ID_evento] = n + 1;
	return true;
}

bool svc_GE_cancelar(EVENTO_T ID_evento, svc_GE_callback_t f_callback){
	SUSCRIPCION_T *fila;
	uint32_t n, i;

	if (!evento_reservado(ID_evento)) return false;

	fila = s_suscritos[ID_evento];
	n = s_num_suscritos[ID_evento];

	for (i = 0; i < n; i++){
		if (fila[i].f_callback == f_callback){
			for (; i + 1 < n; i++) fila[i] = fila[i + 1];    // compactar
			s_num_suscritos[ID_evento] = n - 1;
			return true;
		}
	}
	return false;
}

/* Se copia la fila antes de llamar a las tareas: si una tarea se suscribe o
 * cancela durante el despacho, el recorrido no se salta ni repite ninguna. */
void svc_GE_despachar(EVENTO_T ID_evento, uint32_t auxData){
	svc_GE_callback_t a_llamar[rt_GE_MAX_SUSCRITOS];
	uint32_t n, i;

	if (!evento_reservado(ID_evento)) return;

	n = s_num_suscritos[ID_evento];
	for (i = 0; i < n; i++) a_llamar[i] = s_suscritos[ID_evento][i].f_callback;
	for (i = 0; i < n; i++) a_llamar[i](ID_evento, auxData);
}

bool svc_GE_hubo_overflow(void){
	return s_overflow;
}
