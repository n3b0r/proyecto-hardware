/* *****************************************************************************
 * HAL Watchdog para nRF52840 (6.36 WDT)
 *
 * Cuenta con el reloj de baja frecuencia (32.768 Hz): timeout = (CRV + 1) / 32768.
 * Se alimenta escribiendo WDT_RR_RR_Reload en el canal de recarga 0. Con el
 * depurador parado se pausa, para poder depurar sin que reinicie.
 */
#include "nrf.h"
#include "hal_WDT.h"

#define RESETREAS_DOG      (1u << 1)     /* el ultimo reinicio lo provoco el watchdog */

#define WDT_LFCLK_HZ       32768u
#define WDT_MIN_CRV        0x0Fu

void hal_WDT_iniciar(uint32_t sec){
	uint64_t ticks = (uint64_t)sec * WDT_LFCLK_HZ;
	uint32_t crv;

	if (ticks <= (WDT_MIN_CRV + 1u)){
		crv = WDT_MIN_CRV;
	} else if ((ticks - 1u) > 0xFFFFFFFFu){
		crv = 0xFFFFFFFFu;
	} else {
		crv = (uint32_t)(ticks - 1u);
	}


	// Pausar mientras esta detenido por el depurador
	NRF_WDT->CONFIG = (WDT_CONFIG_SLEEP_Run  << WDT_CONFIG_SLEEP_Pos) |
	                  (WDT_CONFIG_HALT_Pause << WDT_CONFIG_HALT_Pos);
	NRF_WDT->CRV    = crv;
	NRF_WDT->RREN   = WDT_RREN_RR0_Msk;     /* Habilita el canal de recarga 0 */

	// arrancar el watchdog
	NRF_WDT->TASKS_START = 1u;
}

void hal_WDT_feed(void){
	NRF_WDT->RR[0] = WDT_RR_RR_Reload;
}

bool hal_WDT_reinicio_por_WDT(void){
	bool reinicio = (NRF_POWER->RESETREAS & RESETREAS_DOG) != 0u;
	NRF_POWER->RESETREAS = RESETREAS_DOG;     /* se borra escribiendo un 1 */
	return reinicio;
}
