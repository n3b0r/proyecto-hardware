
#include <LPC210x.H>
#include "hal_ws2812.h"
#include "hal_sc.h"

#define NOP4    __nop(); __nop(); __nop(); __nop();
#define NOP8    NOP4 NOP4
#define NOP16   NOP8 NOP8

/* Retardos extra, ademas de lo que tarda hal_gpio_escribir (~15 ciclos, calibrar) */
#define ESPERA_T0H()   NOP8                   /* alto de un 0:  8 NOPs */
#define ESPERA_T1H()   NOP16 NOP16 NOP4       /* alto de un 1: 36 NOPs */
#define ESPERA_T0L()   NOP16 NOP8 NOP4        /* bajo de un 0: 28 NOPs */
#define ESPERA_T1L()                          /* bajo de un 1:  0 NOPs (el bucle ya tarda) */

#define VUELTAS_RESET  20000u    /* >= 20000 ciclos = 333 us con cualquier optimizacion */

static HAL_GPIO_PIN_T  s_pin = 0;
static hal_ws2812_cb_t s_cb_fin = 0;

void hal_ws2812_iniciar(HAL_GPIO_PIN_T pin, hal_ws2812_cb_t cb_fin){
	s_pin = pin;
	s_cb_fin = cb_fin;
	hal_gpio_sentido(pin, HAL_GPIO_PIN_DIR_OUTPUT);
	hal_gpio_escribir(pin, 0);
}

void hal_ws2812_enviar(const uint8_t *grb, uint32_t num_bytes){
	uint32_t i, irq;
	volatile uint32_t k;
	uint8_t  bit;

	irq = hal_sc_entrar();
	for (i = 0; i < num_bytes; i++){
		for (bit = 0x80u; bit != 0u; bit >>= 1){          /* bit 7 primero */
			if (grb[i] & bit){
				hal_gpio_escribir(s_pin, 1); ESPERA_T1H();     /* pulso largo: 1 */
				hal_gpio_escribir(s_pin, 0); ESPERA_T1L();
			} else {
				hal_gpio_escribir(s_pin, 1); ESPERA_T0H();     /* pulso corto: 0 */
				hal_gpio_escribir(s_pin, 0); ESPERA_T0L();
			}
		}
	}
	hal_sc_salir(irq);

	/* Reset: linea baja un rato, con las IRQ ya activas (alargarlo no importa) */
	for (k = 0; k < VUELTAS_RESET; k++) { __nop(); }
	if (s_cb_fin != 0) s_cb_fin();
}
