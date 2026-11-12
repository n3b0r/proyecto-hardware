/*********
 *
 */
#include "drv_consumo.h"
#include "hal_consumo.h"
#include "svc_diagnostico.h"

static CANAL_T s_canal_activo = CANAL_INVALIDO;   // a 1 con la CPU despierta

void drv_consumo_iniciar(void){
	s_canal_activo = svc_DIAGNOSTICO_reservar();
	hal_consumo_iniciar();
	(void)svc_DIAGNOSTICO_senyalar(s_canal_activo);
}

void drv_consumo_esperar(void){
	(void)svc_DIAGNOSTICO_limpiar(s_canal_activo);
	hal_consumo_esperar();             // aqui se queda parada hasta la IRQ
	(void)svc_DIAGNOSTICO_senyalar(s_canal_activo);
}

void drv_consumo_dormir(void){
	(void)svc_DIAGNOSTICO_limpiar(s_canal_activo);
	hal_consumo_dormir();
	(void)svc_DIAGNOSTICO_senyalar(s_canal_activo);
}
