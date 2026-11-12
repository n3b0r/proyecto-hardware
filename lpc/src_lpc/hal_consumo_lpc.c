/* *****************************************************************************
 * P.H.2025: HAL de consumo para LPC2105
 *
 * Implementa hal_consumo.h para el LPC2105 con el registro PCON:
 *  - Idle (bit 0, IDL): para el reloj de la CPU, los periféricos siguen y
 *    cualquier interrupción la despierta (p.e. el timer).
 *  - Power-down (bit 1, PD): para el oscilador y todos los relojes. Solo se
 *    despierta por interrupción externa (EINT0..2). Al despertar el PLL está
 *    desconectado (CCLK = 12 MHz) y hay que volver a configurarlo (switch_PLL).
 */

#include <LPC210x.H>

#include "hal_consumo.h"

#define PCON_IDL       (1u << 0)      /* modo idle */
#define PCON_PD        (1u << 1)      /* modo power-down */
#define EXTWAKE_EINT   (0x07u)        /* EINT0, EINT1 y EINT2 despiertan de power-down */

#define PLLCFG_VAL     (0x24u)        /* igual que Startup.s: M = 5, P = 2 -> 12 MHz * 5 = 60 MHz */
#define PLLCON_PLLE    (1u << 0)
#define PLLCON_PLLC    (1u << 1)
#define PLLSTAT_PLLE   (1u << 8)
#define PLLSTAT_PLLC   (1u << 9)
#define PLLSTAT_PLOCK  (1u << 10)

/* *****************************************************************************
 * Secuencia de feed para que los cambios en PLLCON/PLLCFG tengan efecto.
 * Deben ser dos escrituras consecutivas en el bus; si una interrupción se mete
 * en medio no se aplica, por eso quien la llama comprueba PLLSTAT y la repite.
 * (Estamos en modo usuario y no podemos deshabilitar las interrupciones)
 */
static void feed_PLL(void){
	PLLFEED = 0xAA;
	PLLFEED = 0x55;
}

/* *****************************************************************************
 * Vuelve a poner el PLL tras salir de power-down, igual que hace Startup.s:
 * habilitar, esperar a que enganche (PLOCK) y conectar.
 * No se puede habilitar y conectar a la vez (lo indica el manual).
 */
static void switch_PLL(void){
	PLLCFG = PLLCFG_VAL;
	PLLCON = PLLCON_PLLE;                         /* habilitar */
	do { feed_PLL(); } while ((PLLSTAT & PLLSTAT_PLLE) == 0);
	while ((PLLSTAT & PLLSTAT_PLOCK) == 0) { }    /* esperar a que enganche */
	PLLCON = PLLCON_PLLE | PLLCON_PLLC;           /* conectar */
	do { feed_PLL(); } while ((PLLSTAT & PLLSTAT_PLLC) == 0);
}

/* *****************************************************************************
 * Indica qué interrupciones externas pueden despertar de power-down
 */
void hal_consumo_iniciar(void){
	EXTWAKE = EXTWAKE_EINT;
}

/* *****************************************************************************
 * Modo idle: la CPU se para y la despierta cualquier interrupción (p.e. timer)
 */
void hal_consumo_esperar(void){
	PCON |= PCON_IDL;
}

/* *****************************************************************************
 * Modo power-down: se para todo hasta una interrupción externa.
 * Al despertar se ejecuta la RSI y después se vuelve aquí, donde se recupera el PLL.
 */
void hal_consumo_dormir(void){
	PCON |= PCON_PD;
	switch_PLL();
}
