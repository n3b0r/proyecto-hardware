/* *****************************************************************************
 * HAL Watchdog para LPC2105 (hal_WDT_lpc.c), capitulo 17 del manual
 *
 * El WDT cuenta a PCLK/4 (PCLK = 15 MHz). Se arranca y se alimenta con dos
 * escrituras seguidas en WDFEED (0xAA y 0x55); si se interrumpen entre las
 * dos la secuencia no es valida. Por eso drv_WDT llama a hal_WDT_iniciar y a
 * hal_WDT_feed dentro de una seccion critica.
 */
#include <LPC210x.H>
#include "hal_WDT.h"

#define WDT_PCLK_HZ        15000000u
#define WDT_PRESCALER      4u
#define WDT_TICKS_POR_SEG  (WDT_PCLK_HZ / WDT_PRESCALER)   /* 3.750.000 ticks/s */
#define WDT_MIN_TICKS      0xFFu

#define WDMOD_WDEN         (1u << 0)     /* habilitar */
#define WDMOD_WDRESET      (1u << 1)     /* reiniciar al terminar la cuenta */
#define WDMOD_WDTOF        (1u << 2)     /* el WDT ha terminado la cuenta (lo borra el software) */

void hal_WDT_iniciar(uint32_t sec){
	uint32_t ticks;

	if (sec == 0u){
		ticks = WDT_MIN_TICKS;
	} else if (sec > (0xFFFFFFFFu / WDT_TICKS_POR_SEG)){
		ticks = 0xFFFFFFFFu;
	} else {
		ticks = sec * WDT_TICKS_POR_SEG;
	}

	WDTC  = ticks;                        /* tiempo maximo sin alimentar */
	WDMOD = WDMOD_WDEN | WDMOD_WDRESET;   /* habilita y reinicia al vencer */
	hal_WDT_feed();                       /* la primera alimentacion arranca la cuenta */
}

void hal_WDT_feed(void){
	WDFEED = 0xAAu;            /* se llama con las IRQ deshabilitadas (drv_WDT) */
	WDFEED = 0x55u;
}

bool hal_WDT_reinicio_por_WDT(void){
	bool reinicio = (WDMOD & WDMOD_WDTOF) != 0u;
	WDMOD &= ~WDMOD_WDTOF;
	return reinicio;
}
