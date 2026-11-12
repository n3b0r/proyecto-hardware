/* *****************************************************************************
 * P.H.2025: HAL de consumo para LPC2105
 *
 * Implementa hal_consumo.h para el LPC2105 con el registro PCON:
 *  - Idle (bit 0, IDL): para el reloj de la CPU, los perifericos siguen y
 *    cualquier interrupcion la despierta (p.e. el timer).
 *  - Power-down (bit 1, PD): para el oscilador y todos los relojes. Solo se
 *    despierta por interrupcion externa (EINT0..2) de las habilitadas en
 *    EXTWAKE (lo configura hal_ext_int para los botones).
 *
 * Dormir es "modo reinicio": al despertar se reinicia la ejecucion saltando a
 * Reset_Handler (Startup.s), que vuelve a configurar el PLL, las pilas y las
 * variables, y vuelve a entrar en main. Asi el LPC se comporta igual que el
 * nRF52840, que se reinicia al salir de System OFF.
 */

#include <LPC210x.H>

#include "hal_consumo.h"

#define PCON_IDL       (1u << 0)      /* modo idle */
#define PCON_PD        (1u << 1)      /* modo power-down */
#define EXTINT_TODAS   (0x07u)        /* flags de EINT0, EINT1 y EINT2 */
#define VIC_TODAS      (0xFFFFFFFFu)

extern void Reset_Handler(void);      /* Startup.s */

/* *****************************************************************************
 * No hace falta preparar nada: las fuentes para despertar las configura
 * hal_ext_int (EXTWAKE) al iniciar los botones.
 */
void hal_consumo_iniciar(void){
}

/* *****************************************************************************
 * Modo idle: la CPU se para y la despierta cualquier interrupcion (p.e. timer)
 */
void hal_consumo_esperar(void){
	PCON |= PCON_IDL;
}

/* *****************************************************************************
 * Modo power-down: se para todo hasta una interrupcion externa y despues se
 * reinicia la ejecucion. No retorna.
 */
void hal_consumo_dormir(void){
	EXTINT = EXTINT_TODAS;      /* con algun flag a 1 no se entraria en power-down (manual 3.6.2) */
	PCON |= PCON_PD;

	/* Despierto (tras ejecutarse la RSI del boton, si estaba habilitada) */
	VICIntEnClr = VIC_TODAS;    /* que no salte ninguna RSI mientras se reinicia */
	Reset_Handler();
}
