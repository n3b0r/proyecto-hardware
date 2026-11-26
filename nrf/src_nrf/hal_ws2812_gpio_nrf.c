/* *****************************************************************************
 * HAL de la tira WS2812B para nrf
 
 * Cada bit dura 1,25 us = 80 ciclos a 64 MHz:
 *   bit 0: linea alta 22 ciclos (~350 ns) y baja el resto
 *   bit 1: linea alta 51 ciclos (~800 ns) y baja el resto
 * Al final, linea baja 300 us (reset): los LEDs aplican los colores.
 *
 * Tiempos medidos con el contador de ciclos DWT->CYCCNT, para que no cambien
 * entre -O0 y -O3. 
 */
#include "nrf.h"
#include "hal_ws2812.h"
#include "hal_sc.h"

#define CICLOS_T0H     22u      /* alto de un 0 */
#define CICLOS_T1H     51u      /* alto de un 1 */
#define CICLOS_BIT     80u      /* periodo de bit */
#define CICLOS_RESET   19200u   /* 300 us */

static uint32_t        s_pin = 0;          /* mascara del pin en P0 */
static hal_ws2812_cb_t s_cb_fin = 0;

/* Espera hasta que hayan pasado n ciclos desde el instante t */
static void esperar_desde(uint32_t t, uint32_t n){
	while ((DWT->CYCCNT - t) < n) { }
}

void hal_ws2812_iniciar(HAL_GPIO_PIN_T pin, hal_ws2812_cb_t cb_fin){
	s_cb_fin = cb_fin;
	s_pin = 1u << pin;

	NRF_P0->OUTCLR = s_pin; 
	hal_gpio_escribir(pin, 0);

	CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;   /* activar el contador de ciclos */
	DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

void hal_ws2812_enviar(const uint8_t *grb, uint32_t num_bytes){
	uint32_t i, t, alto, irq;
	uint8_t  bit;

	irq = hal_sc_entrar();
	for (i = 0; i < num_bytes; i++){
		for (bit = 0x80u; bit != 0u; bit >>= 1){            /* bit 7 primero */
			alto = (grb[i] & bit) ? CICLOS_T1H : CICLOS_T0H;
			t = DWT->CYCCNT;
			NRF_P0->OUTSET = s_pin;                          /* linea a 1 */
			esperar_desde(t, alto);
			NRF_P0->OUTCLR = s_pin;                          /* linea a 0 */
			esperar_desde(t, CICLOS_BIT);
		}
	}
	hal_sc_salir(irq);

	esperar_desde(DWT->CYCCNT, CICLOS_RESET);               /* reset, con IRQ ya activas */
	if (s_cb_fin != 0) s_cb_fin();
}
