/* *****************************************************************************
 * HAL de consumo para nRF52840
 *
 *  - Esperar: WFI, la CPU se para hasta la siguiente interrupcion.
 *  - Dormir: System OFF (5.3.3), el modo de menor consumo. Solo se sale con
 *    la senyal DETECT de un pin con SENSE configurado (lo hace hal_ext_int
 *    para los botones) o con un reset, y en ambos casos el sistema se reinicia.
 */
#include "nrf.h"
#include "hal_consumo.h"

#define SYSTEMOFF_ENTRAR  1u

void hal_consumo_iniciar(void){
}

void hal_consumo_esperar(void){
	__WFI();
}

/* No retorna: al despertar el sistema se reinicia */
void hal_consumo_dormir(void){
	NRF_POWER->SYSTEMOFF = SYSTEMOFF_ENTRAR;
	__DSB();
	/* Con el depurador conectado el System OFF es emulado y la CPU sigue:
	 * se queda aqui hasta que el reset la saque */
	while (1) { __WFE(); }
}
