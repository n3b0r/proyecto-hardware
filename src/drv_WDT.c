
#include <stdbool.h>
#include "drv_wdt.h"
#include "hal_WDT.h"

static bool s_iniciado = false;

void drv_wdt_iniciar(uint32_t sec){
	if (sec == 0u) return;

	hal_WDT_iniciar(sec);
	s_iniciado = true;
}

void drv_wdt_alimentar(void){
	if (!s_iniciado) return;

	hal_WDT_feed();
}
