/* *****************************************************************************
 * Servicio de alarmas (svc_alarma)
 *
 * Tabla estatica de svc_ALARMAS_MAX alarmas. Cada alarma activa guarda el
 * tiempo que le queda (restante_ms), que se descuenta en cada activacion
 * periodica; las periodicas guardan tambien su periodo para recargarse.
 *
 * Al vencer una alarma se llama a cb_a_llamar desde el programa (no desde una
 * RSI). Si es rt_FIFO_encolar, puede coincidir con una RSI que tambien encola;
 * esa carrera la resuelve la propia cola con su seccion critica. La tabla de
 * alarmas solo se usa desde el programa, asi que no necesita protegerse.
 */
#include "svc_alarma.h"
#include "svc_GE.h"
#include "svc_diagnostico.h"
#include "drv_tiempo.h"

#define BIT_PERIODICA    (1u << 31)
#define FLAGS_DESPL      24u
#define FLAGS_MASCARA    0x7Fu
#define RETARDO_MASCARA  SVC_ALARMA_RETARDO_MAX_MS

#define PRIORIDAD_ACTUALIZAR  0u   /* las alarmas se revisan antes que el resto de tareas */

typedef struct {
	bool     activa;
	bool     periodica;
	uint8_t  flags7;
	uint32_t retardo_ms;     /* periodo para recargar las periodicas */
	uint32_t restante_ms;    /* tiempo hasta que venza */
	EVENTO_T ID_evento;
	uint32_t auxData;
} ALARMA_T;

static ALARMA_T        s_alarmas[svc_ALARMAS_MAX];
static svc_alarma_cb_t s_cb_a_llamar = 0;
static EVENTO_T        s_ev_periodico = ev_VOID;
static bool            s_overflow = false;

/* No quedan alarmas libres: se anota siempre; fuera de los tests se senyala el error y se para */
static void overflow(void){
	s_overflow = true;
#ifndef SVC_ALARMA_TEST
	svc_DIAGNOSTICO_error();
	while (1) { /* parada por overflow */ }
#endif
}

/* Posicion de la alarma activa del evento, o svc_ALARMAS_MAX si no hay */
static uint32_t buscar_alarma(EVENTO_T ID_evento){
	uint32_t i;
	for (i = 0; i < svc_ALARMAS_MAX; i++){
		if (s_alarmas[i].activa && s_alarmas[i].ID_evento == ID_evento) return i;
	}
	return svc_ALARMAS_MAX;
}

/* Primera alarma libre, o svc_ALARMAS_MAX si estan todas ocupadas */
static uint32_t buscar_libre(void){
	uint32_t i;
	for (i = 0; i < svc_ALARMAS_MAX; i++){
		if (!s_alarmas[i].activa) return i;
	}
	return svc_ALARMAS_MAX;
}

void svc_alarma_iniciar(svc_alarma_cb_t cb_a_llamar){
	uint32_t i;

	for (i = 0; i < svc_ALARMAS_MAX; i++) s_alarmas[i].activa = false;
	s_cb_a_llamar = cb_a_llamar;
	s_overflow = false;

	s_ev_periodico = svc_GE_reservar_ID();
	(void)svc_GE_suscribir(s_ev_periodico, PRIORIDAD_ACTUALIZAR, svc_alarma_actualizar);
	drv_tiempo_periodico_ms(SVC_ALARMA_PERIODO_MS, cb_a_llamar, s_ev_periodico);
}

uint32_t svc_alarma_codificar(bool periodica, uint32_t retardo_ms, uint8_t flags7){
	uint32_t alarma_flags;

	if (retardo_ms > SVC_ALARMA_RETARDO_MAX_MS) retardo_ms = SVC_ALARMA_RETARDO_MAX_MS;

	alarma_flags = retardo_ms;
	alarma_flags |= ((uint32_t)flags7 & FLAGS_MASCARA) << FLAGS_DESPL;
	if (periodica) alarma_flags |= BIT_PERIODICA;
	return alarma_flags;
}

void svc_alarma_activar(uint32_t alarma_flags, EVENTO_T ID_evento, uint32_t auxData){
	uint32_t retardo_ms = alarma_flags & RETARDO_MASCARA;
	uint32_t pos;

	if (ID_evento == ev_VOID) return;

	pos = buscar_alarma(ID_evento);

	if (retardo_ms == 0){                       /* cancelar */
		if (pos < svc_ALARMAS_MAX) s_alarmas[pos].activa = false;
		return;
	}

	if (pos == svc_ALARMAS_MAX){                /* alarma nueva */
		pos = buscar_libre();
		if (pos == svc_ALARMAS_MAX){
			overflow();
			return;                             /* solo se llega aqui en los tests */
		}
	}

	s_alarmas[pos].periodica   = (alarma_flags & BIT_PERIODICA) != 0;
	s_alarmas[pos].flags7      = (uint8_t)((alarma_flags >> FLAGS_DESPL) & FLAGS_MASCARA);
	s_alarmas[pos].retardo_ms  = retardo_ms;
	s_alarmas[pos].restante_ms = retardo_ms;
	s_alarmas[pos].ID_evento   = ID_evento;
	s_alarmas[pos].auxData     = auxData;
	s_alarmas[pos].activa      = true;
}

void svc_alarma_actualizar(EVENTO_T ID_evento, uint32_t auxData){
	uint32_t i;
	EVENTO_T ev_vencido;
	uint32_t aux_vencido;

	(void)auxData;
	if (ID_evento != s_ev_periodico || ID_evento == ev_VOID) return;

	for (i = 0; i < svc_ALARMAS_MAX; i++){
		if (!s_alarmas[i].activa) continue;

		if (s_alarmas[i].restante_ms > SVC_ALARMA_PERIODO_MS){
			s_alarmas[i].restante_ms -= SVC_ALARMA_PERIODO_MS;
			continue;
		}

		/* vence: se actualiza la alarma antes de avisar */
		ev_vencido  = s_alarmas[i].ID_evento;
		aux_vencido = s_alarmas[i].auxData;
		if (s_alarmas[i].periodica){
			s_alarmas[i].restante_ms = s_alarmas[i].retardo_ms;
		} else {
			s_alarmas[i].activa = false;
		}
		if (s_cb_a_llamar != 0) s_cb_a_llamar(ev_vencido, aux_vencido);
	}
}

bool svc_alarma_hubo_overflow(void){
	return s_overflow;
}
