/* *****************************************************************************
 * HAL Watchdog para LPC2105 (hal_WDT_lpc.c)
 */
#include <LPC210x.H>
#include "hal_WDT.h"
#include "hal_sc.h"

#define WDT_PCLK_HZ        15000000u
#define WDT_PRESCALER      4u
#define WDT_TICKS_POR_SEG  (WDT_PCLK_HZ / WDT_PRESCALER)   /* 3.750.000 ticks/s */
#define WDT_MIN_TICKS      0xFFu

void hal_WDT_iniciar(uint32_t sec){
	uint32_t ticks;

	if (sec == 0u){
		ticks = WDT_MIN_TICKS;
	} else if (sec > (0xFFFFFFFFu / WDT_TICKS_POR_SEG)){
		ticks = 0xFFFFFFFFu;
	} else {
		ticks = sec * WDT_TICKS_POR_SEG;
	}

	WDTC  = ticks;          // Timeout watchdog
	WDMOD = 0x03u;          // Bit 0 (WDEN)=1: habilita; Bit 1 (WDRESET)=1: reinicio 
	hal_WDT_feed();         // Primera alimentacion para arrancar la cuenta
}

void hal_WDT_feed(void){
	uint32_t estado_irq = hal_sc_entrar();
	WDFEED = 0xAAu;
	WDFEED = 0x55u;
	hal_sc_salir(estado_irq);
}