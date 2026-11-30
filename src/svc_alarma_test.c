/* ************
 *
 * Test automatico del servicio de alarmas. Solo se compila con SVC_ALARMA_TEST
 * (config.h, MODO_TESTS). Supone SVC_ALARMA_PERIODO_MS = 10.
 * El test para la activacion periodica hardware y simula los periodos
 * llamando a svc_alarma_actualizar. Devuelve 0 si todo es correcto o una mascara:
 *   bit0 (1)    svc_alarma_codificar no empaqueta bien los campos
 *   bit1 (2)    svc_alarma_actualizar no esta suscrita al evento periodico
 *   bit2 (4)    una alarma esporadica no salta en su momento o salta mas de una vez
 *   bit3 (8)    una alarma periodica no se repite con su periodo
 *   bit4 (16)   un retardo que no es multiplo del periodo no se redondea hacia arriba
 *   bit5 (32)   reprogramar no reinicia el tiempo o no cambia el auxData
 *   bit6 (64)   cancelar (retardo 0) no evita que salte
 *   bit7 (128)  no hay overflow con una alarma de mas, o lo hay antes
 *   bit8 (256)  una alarma cancelada o vencida no deja su hueco libre
 *   bit9 (512)  se tratan eventos que no son el periodico, o ev_VOID
 */
#include "svc_alarma.h"
#include "svc_GE.h"
#include "drv_tiempo.h"

#ifdef SVC_ALARMA_TEST

#define AVISOS_MAX 16u

static uint32_t s_avisos_n;
static EVENTO_T s_aviso_id[AVISOS_MAX];
static uint32_t s_aviso_aux[AVISOS_MAX];
static EVENTO_T s_ev_periodico_test;

/* Sustituye a rt_FIFO_encolar: apunta los avisos de alarma */
static void capturar(uint32_t ID_evento, uint32_t auxData){
	if (s_avisos_n < AVISOS_MAX){
		s_aviso_id[s_avisos_n]  = ID_evento;
		s_aviso_aux[s_avisos_n] = auxData;
	}
	s_avisos_n++;
}

static void avisos_reset(void){
	s_avisos_n = 0;
}

/* Simula n periodos de la activacion periodica */
static void pasar_periodos(uint32_t n){
	while (n-- > 0) svc_alarma_actualizar(s_ev_periodico_test, 0);
}

static EVENTO_T ev_llenado(uint32_t i){
	return (EVENTO_T)((i < 4u) ? (2u + i) : (5u + i));
}

/* Vacia todas las alarmas cancelando los eventos 1..EVENTOS_MAX */
static void cancelar_todas(void){
	EVENTO_T ev;
	for (ev = 1; ev <= EVENTOS_MAX; ev++) svc_alarma_activar(0, ev, 0);
}

uint32_t svc_alarma_test(void){
	const EVENTO_T EV_A = 5, EV_B = 6, EV_C = 7, EV_D = 8;
	uint32_t errores = 0;
	uint32_t i;

	/* Codificacion: bit 31 periodica, bits 30..24 flags, bits 23..0 retardo */
	if (svc_alarma_codificar(false, 500, 0) != 500u)                                  errores |= 1;
	if (svc_alarma_codificar(true, 500, 0x05) != (0x80000000u | (5u << 24) | 500u))   errores |= 1;
	if (svc_alarma_codificar(false, 0xFFFFFFFFu, 0) != SVC_ALARMA_RETARDO_MAX_MS)      errores |= 1;
	if (svc_alarma_codificar(false, 1, 0xFF) != ((0x7Fu << 24) | 1u))                 errores |= 1;

	/* Iniciar: con svc_GE recien iniciado el evento periodico es el 1 */
	svc_GE_iniciar();
	svc_alarma_iniciar(capturar);
	drv_tiempo_periodico_ms(0, 0, 0);          /* el test simula los periodos */
	s_ev_periodico_test = 1;

	/* La activacion periodica llega a svc_alarma_actualizar a traves de svc_GE */
	avisos_reset();
	svc_alarma_activar(svc_alarma_codificar(false, 10, 0), EV_A, 11);
	svc_GE_despachar(s_ev_periodico_test, 0);
	if (s_avisos_n != 1 || s_aviso_id[0] != EV_A || s_aviso_aux[0] != 11) errores |= 2;

	/* Esporadica de 30 ms: salta en el periodo 3 y solo una vez */
	avisos_reset();
	svc_alarma_activar(svc_alarma_codificar(false, 30, 0), EV_A, 1);
	pasar_periodos(2);
	if (s_avisos_n != 0) errores |= 4;
	pasar_periodos(1);
	if (s_avisos_n != 1 || s_aviso_id[0] != EV_A || s_aviso_aux[0] != 1) errores |= 4;
	pasar_periodos(5);
	if (s_avisos_n != 1) errores |= 4;

	/* Periodica de 20 ms: periodos 2, 4 y 6 */
	avisos_reset();
	svc_alarma_activar(svc_alarma_codificar(true, 20, 0), EV_B, 2);
	pasar_periodos(1);
	if (s_avisos_n != 0) errores |= 8;
	pasar_periodos(1);
	if (s_avisos_n != 1) errores |= 8;
	pasar_periodos(4);
	if (s_avisos_n != 3 || s_aviso_id[2] != EV_B || s_aviso_aux[2] != 2) errores |= 8;
	svc_alarma_activar(0, EV_B, 0);

	/* 25 ms con periodo de 10: salta en el periodo 3 */
	avisos_reset();
	svc_alarma_activar(svc_alarma_codificar(false, 25, 0), EV_C, 3);
	pasar_periodos(2);
	if (s_avisos_n != 0) errores |= 16;
	pasar_periodos(1);
	if (s_avisos_n != 1) errores |= 16;

	/* Reprogramar a los 2 periodos: vuelve a contar 30 ms y usa el nuevo aux */
	avisos_reset();
	svc_alarma_activar(svc_alarma_codificar(false, 30, 0), EV_A, 100);
	pasar_periodos(2);
	svc_alarma_activar(svc_alarma_codificar(false, 30, 0), EV_A, 200);
	pasar_periodos(2);
	if (s_avisos_n != 0) errores |= 32;
	pasar_periodos(1);
	if (s_avisos_n != 1 || s_aviso_aux[0] != 200) errores |= 32;
	pasar_periodos(5);
	if (s_avisos_n != 1) errores |= 32;

	/* Cancelar con retardo 0 */
	avisos_reset();
	svc_alarma_activar(svc_alarma_codificar(true, 10, 0), EV_D, 4);
	svc_alarma_activar(svc_alarma_codificar(false, 0, 0), EV_D, 0);
	pasar_periodos(5);
	if (s_avisos_n != 0) errores |= 64;

	/* Overflow: caben svc_ALAMAS_MAX alarmas, la quinta no */
	cancelar_todas();
	cancelar_todas();
	for (i = 0; i < svc_ALARMAS_MAX; i++){
		if (ev_llenado(i) > EVENTOS_MAX){     //no quedan eventos para llenar la tabla 
			errores |= 128;
			break;
		}
		svc_alarma_activar(svc_alarma_codificar(false, 1000, 0), ev_llenado(i), 0);
	}
	if (svc_alarma_hubo_overflow()) errores |= 128;
	svc_alarma_activar(svc_alarma_codificar(false, 1000, 0), 2, 0);   /* reprogramar no es nueva */
	if (svc_alarma_hubo_overflow()) errores |= 128;
	svc_alarma_activar(svc_alarma_codificar(false, 10, 0), EV_B, 0);
	if (!svc_alarma_hubo_overflow()) errores |= 128;
	avisos_reset();
	pasar_periodos(1);
	if (s_avisos_n != 0) errores |= 128;                              /* EV_B no se programo */

	/* Hueco libre tras cancelar */
	svc_alarma_activar(0, 3, 0);
	avisos_reset();
	svc_alarma_activar(svc_alarma_codificar(false, 10, 0), EV_B, 9);
	pasar_periodos(1);
	if (s_avisos_n != 1 || s_aviso_id[0] != EV_B) errores |= 256;
	/* y tras vencer la esporadica, otra vez hay sitio */
	avisos_reset();
	svc_alarma_activar(svc_alarma_codificar(false, 10, 0), EV_C, 9);
	pasar_periodos(1);
	if (s_avisos_n != 1 || s_aviso_id[0] != EV_C) errores |= 256;

	/* Otros eventos no hacen avanzar las alarmas */
	cancelar_todas();
	avisos_reset();
	svc_alarma_activar(svc_alarma_codificar(false, 10, 0), EV_A, 0);
	svc_alarma_actualizar(EV_A, 0);
	svc_alarma_actualizar(ev_VOID, 0);
	if (s_avisos_n != 0) errores |= 512;
	svc_alarma_activar(svc_alarma_codificar(false, 10, 0), ev_VOID, 0);
	pasar_periodos(1);
	if (s_avisos_n != 1 || s_aviso_id[0] != EV_A) errores |= 512;

	/* Dejar el servicio limpio */
	cancelar_todas();
	svc_GE_iniciar();
	return errores;
}

#else
/* Sin SVC_ALARMA_TEST este fichero queda vacio: evita el aviso de unidad vacia */
typedef int svc_alarma_test_vacio_t;
#endif
