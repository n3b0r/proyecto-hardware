/* *****************************************************************************
 * Run-time: gestor de eventos (rt_GE)
 *
 * El lanzador comprueba la cola y, si esta vacia, espera. Si una interrupcion
 * encola justo entre la comprobacion y la espera, el evento se trata en el
 * siguiente despertar (como mucho un periodo de la activacion periodica).
 */
#include "rt_GE.h"
#include "rt_fifo.h"
#include "svc_GE.h"
#include "svc_alarma.h"
#include "drv_consumo.h"
#include "drv_tiempo.h"
#include "drv_WDT.h"
#include "rt_estadisticas.h"

#define PRIORIDAD_INACTIVIDAD     0u     /* el evento de inactividad solo lo trata rt_GE */
#define PRIORIDAD_EVENTO_USUARIO  255u   /* la ultima: la aplicacion trata antes el evento */

static rt_GE_f_antes_de_dormir_t s_f_antes_de_dormir = 0;
static EVENTO_T                  s_ev_inactividad = ev_VOID;

#ifdef RT_GE_TEST
static uint32_t s_veces_dormido = 0;
#endif

/* (Re)arranca la cuenta de inactividad */
static void programar_inactividad(void){
	svc_alarma_activar(svc_alarma_codificar(false, rt_GE_TIMEOUT_INACTIVIDAD_MS, 0),
	                   s_ev_inactividad, 0);
}

/* Prepara la aplicacion y duerme.  */
static void dormir(void){
	if (s_f_antes_de_dormir != 0) s_f_antes_de_dormir();
#ifdef RT_GE_TEST
	s_veces_dormido++;
#else
	drv_consumo_dormir();
#endif
	programar_inactividad();
}

/* Tarea de rt_GE: suscrita al evento de inactividad y a los de usuario */
static void rt_GE_actualizar(EVENTO_T ID_evento, uint32_t auxData){
	(void)auxData;
	if (ID_evento == s_ev_inactividad){
		dormir();
	} else {
		programar_inactividad();     /* evento de usuario: vuelve a contar */
	}
}

/* Saca un evento y lo reparte. false si la cola estaba vacia */
static bool tratar_un_evento(void){
	EVENTO_T    ID_evento;
	uint32_t    auxData;
	Tiempo_us_t TS;
	uint8_t     pendientes = rt_FIFO_extraer(&ID_evento, &auxData, &TS);

	if (pendientes == 0) return false;
	rt_estadisticas_evento_inicio(ID_evento, TS, pendientes);
	svc_GE_despachar(ID_evento, auxData);
	rt_estadisticas_evento_fin();
	return true;
}

void rt_GE_iniciar(rt_GE_f_antes_de_dormir_t f_antes_de_dormir){
	s_f_antes_de_dormir = f_antes_de_dormir;
#ifdef RT_GE_TEST
	s_veces_dormido = 0;
#endif

	rt_FIFO_inicializar();
	rt_estadisticas_reiniciar();
	svc_GE_iniciar();
	svc_alarma_iniciar(rt_FIFO_encolar);

	s_ev_inactividad = svc_GE_reservar_ID();
	(void)svc_GE_suscribir(s_ev_inactividad, PRIORIDAD_INACTIVIDAD, rt_GE_actualizar);
	programar_inactividad();
}

bool rt_GE_registrar_evento_usuario(EVENTO_T ev){
	return svc_GE_suscribir(ev, PRIORIDAD_EVENTO_USUARIO, rt_GE_actualizar);
}

void rt_GE_lanzador(void){
	drv_WDT_iniciar(rt_GE_TIMEOUT_WDT_S);
	while (1){
		drv_WDT_alimentar();
		if (!tratar_un_evento()){
			rt_estadisticas_espera_inicio();
			drv_consumo_esperar();
			rt_estadisticas_espera_fin();
		}
	}
}

#ifdef RT_GE_TEST
bool rt_GE_tratar_un_evento(void){
	return tratar_un_evento();
}

uint32_t rt_GE_veces_dormido(void){
	return s_veces_dormido;
}
#endif
