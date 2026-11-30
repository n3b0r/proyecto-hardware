/* *****************************************************************************
 * Driver del watchdog (drv_WDT)
 *
 * Arrancar y alimentar el watchdog no se puede interrumpir (en el LPC la
 * secuencia 0xAA, 0x55 debe ir seguida)
 */
#include "drv_WDT.h"
#include "hal_WDT.h"
#include "drv_sc.h"

static bool s_iniciado = false;

void drv_WDT_iniciar(uint32_t sec){
	if (sec == 0u) return;

	hal_WDT_iniciar(sec);
	s_iniciado = true;
}

void drv_WDT_alimentar(void){
	if (!s_iniciado) return;

	hal_WDT_feed();
}

bool drv_WDT_hubo_reinicio(void){
	return hal_WDT_reinicio_por_WDT();
}
