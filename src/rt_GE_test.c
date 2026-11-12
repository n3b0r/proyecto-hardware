/* ************
 *
 * Test automatico del gestor de eventos. Solo se compila con RT_GE_TEST
 * (config.h, MODO_TESTS). Se para la activacion periodica hardware y se
 * simulan los periodos encolando el evento periodico de svc_alarma, que tras
 * rt_GE_iniciar() es el 1 (el de inactividad es el 2).
 * Devuelve 0 si todo es correcto o una mascara:
 *   bit0 (1)   tratar_un_evento no devuelve false con la cola vacia o true con eventos
 *   bit1 (2)   se duerme antes de tiempo sin eventos de usuario
 *   bit2 (4)   no se duerme al cumplirse el tiempo de inactividad
 *   bit3 (8)   no se llama a f_antes_de_dormir antes de dormir
 *   bit4 (16)  un evento de usuario no reinicia la cuenta de inactividad
 *   bit5 (32)  la aplicacion no recibe su evento de usuario al registrarlo en rt_GE
 *   bit6 (64)  tras dormir (plataforma que continua) no se vuelve a contar
 *   bit7 (128) se registra como evento de usuario un evento no reservado
 */
#include "rt_GE.h"
#include "rt_fifo.h"
#include "svc_GE.h"
#include "svc_alarma.h"
#include "drv_tiempo.h"

#ifdef RT_GE_TEST

#define EV_PERIODICO_ALARMAS  1u
#define PERIODOS_TIMEOUT      (rt_GE_TIMEOUT_INACTIVIDAD_MS / SVC_ALARMA_PERIODO_MS)

static uint32_t s_veces_antes_dormir;
static uint32_t s_veces_tarea_app;

static void antes_de_dormir_test(void){
	s_veces_antes_dormir++;
}

/* Tarea de la aplicacion suscrita al evento de usuario */
static void tarea_app(EVENTO_T id, uint32_t aux){
	(void)id; (void)aux;
	s_veces_tarea_app++;
}

/* Simula n periodos: encola el evento periodico y trata todo lo pendiente */
static void pasar_periodos(uint32_t n){
	while (n-- > 0){
		rt_FIFO_encolar(EV_PERIODICO_ALARMAS, 0);
		while (rt_GE_tratar_un_evento()) { }
	}
}

uint32_t rt_GE_test(void){
	EVENTO_T ev_usuario;
	uint32_t errores = 0;

	s_veces_antes_dormir = 0;
	s_veces_tarea_app = 0;
	rt_GE_iniciar(antes_de_dormir_test);
	drv_tiempo_periodico_ms(0, 0, 0);          /* el test simula los periodos */

	/* Lanzador con la cola vacia y con un evento */
	if (rt_GE_tratar_un_evento()) errores |= 1;
	rt_FIFO_encolar(EV_PERIODICO_ALARMAS, 0);
	if (!rt_GE_tratar_un_evento()) errores |= 1;

	/* Inactividad sin eventos de usuario: duerme justo al cumplir el tiempo */
	pasar_periodos(PERIODOS_TIMEOUT - 2);       /* (ya ha pasado 1 periodo arriba) */
	if (rt_GE_veces_dormido() != 0) errores |= 2;
	pasar_periodos(1);
	if (rt_GE_veces_dormido() != 1) errores |= 4;
	if (s_veces_antes_dormir != 1) errores |= 8;

	/* Tras despertar (si la plataforma continua) vuelve a contar */
	pasar_periodos(PERIODOS_TIMEOUT);
	if (rt_GE_veces_dormido() != 2) errores |= 64;

	/* Eventos de usuario: no se puede registrar uno no reservado */
	if (rt_GE_registrar_evento_usuario(EVENTOS_MAX)) errores |= 128;
	ev_usuario = svc_GE_reservar_ID();
	if (!svc_GE_suscribir(ev_usuario, 0, tarea_app))   errores |= 32;
	if (!rt_GE_registrar_evento_usuario(ev_usuario))   errores |= 32;

	/* A mitad de cuenta llega un evento de usuario: se reinicia */
	pasar_periodos(PERIODOS_TIMEOUT / 2);
	rt_FIFO_encolar(ev_usuario, 0);
	while (rt_GE_tratar_un_evento()) { }
	if (s_veces_tarea_app != 1) errores |= 32;
	pasar_periodos(PERIODOS_TIMEOUT - 1);
	if (rt_GE_veces_dormido() != 2) errores |= 16;
	pasar_periodos(1);
	if (rt_GE_veces_dormido() != 3) errores |= 16;

	/* Dejar el runtime limpio */
	rt_FIFO_inicializar();
	svc_GE_iniciar();
	return errores;
}

#else
/* Sin RT_GE_TEST este fichero queda vacio: evita el aviso de unidad vacia */
typedef int rt_GE_test_vacio_t;
#endif
