/* *****************************************************************************
 * Servicio de diagnostico (svc_DIAGNOSTICO)
 *
 * El canal n se corresponde con el monitor n de drv_monitor. Los canales se
 * reparten en orden: el 1 es el de error y el resto segun los van pidiendo
 * los modulos al inicializarse.
 * El estado de cada canal se guarda en una mascara de bits (bit n = canal n).
 */
#include "svc_diagnostico.h"
#include "drv_monitor.h"

#define CANAL_ERROR  1u

static bool     s_iniciado = false;
static uint32_t s_num_canales = 0;         // canales disponibles (monitores de la placa)
static uint32_t s_siguiente_libre = 0;     // siguiente canal a reservar
static uint32_t s_senyalados = 0;          // bit n a 1 si el canal n esta a 1
static bool     s_error_marcado = false;

/* true si el canal ya se ha repartido (incluido el de error) */
static bool canal_reservado(CANAL_T canal){
	return (canal != CANAL_INVALIDO) && (canal < s_siguiente_libre);
}

ERR_T svc_DIAGNOSTICO_iniciar(void){
	uint32_t monitores = drv_monitor_iniciar();

	s_num_canales = (monitores < DIAG_CANALES_MAX) ? monitores : DIAG_CANALES_MAX;
	s_senyalados = 0;
	s_error_marcado = false;

	if (s_num_canales == 0){
		s_iniciado = false;
		return DIAG_ERR_NO_INICIADO;
	}

	s_siguiente_libre = CANAL_ERROR + 1u;  // el canal de error queda reservado
	s_iniciado = true;
	return DIAG_OK;
}

CANAL_T svc_DIAGNOSTICO_reservar(void){
	if (!s_iniciado || s_siguiente_libre > s_num_canales){
		return CANAL_INVALIDO;
	}
	return s_siguiente_libre++;
}

ERR_T svc_DIAGNOSTICO_senyalar(CANAL_T canal){
	if (!s_iniciado) return DIAG_ERR_NO_INICIADO;
	if (!canal_reservado(canal)) return DIAG_ERR_CANAL_INVALIDO;

	s_senyalados |= (1u << canal);
	drv_monitor_marcar(canal);
	return DIAG_OK;
}

ERR_T svc_DIAGNOSTICO_limpiar(CANAL_T canal){
	if (!s_iniciado) return DIAG_ERR_NO_INICIADO;
	if (!canal_reservado(canal)) return DIAG_ERR_CANAL_INVALIDO;
	if (canal == CANAL_ERROR && s_error_marcado) return DIAG_OK;  // el error no se borra

	s_senyalados &= ~(1u << canal);
	drv_monitor_desmarcar(canal);
	return DIAG_OK;
}

void svc_DIAGNOSTICO_error(void){
	if (!s_iniciado) return;
	(void)svc_DIAGNOSTICO_senyalar(CANAL_ERROR);
	s_error_marcado = true;
}

#ifdef SVC_DIAGNOSTICO_TEST
bool svc_DIAGNOSTICO_esta_senyalado(CANAL_T canal){
	if (!s_iniciado || !canal_reservado(canal)) return false;
	return (s_senyalados & (1u << canal)) != 0;
}
#endif
