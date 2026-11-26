/* *****************************************************************************
 * HAL de la tira WS2812B para nRF52840
 *
 * Cada bit (hoja de datos WS2812B, periodo ~1,25 us):
 *   bit 0: linea alta ~0,4 us y baja ~0,85 us
 *   bit 1: linea alta ~0,85 us y baja ~0,4 us
 * Al final, linea baja > 50 us (reset): los LEDs aplican los colores.
 *
 * Los tiempos se hacen con NOPs (a 64 MHz, 1 NOP = 1 ciclo = 15,6 ns)
 *
 * Se envia con las IRQ deshabilitadas: una interrupcion en mitad de un pulso
 * lo alargaria y un 0 se leeria como 1. Lo que llegue mientras tanto queda
 * pendiente y se atiende al terminar.
 */
#include "nrf.h"
#include "hal_ws2812.h"
#include "hal_sc.h"

//la macro __OPTIMISE_LEVEL la define el compilador solo
#if defined(__OPTIMISE_LEVEL) && (__OPTIMISE_LEVEL == 0)
	// -O0: las llamadas tardan mas, se ponen menos NOPs
	#define ESPERA_T0H()                          /* 0 NOPs: la llamada ya tarda ~25 ciclos */
	#define ESPERA_T1H()   NOP16 NOP8             /* 24 NOPs */
	#define ESPERA_T0L()   NOP16                  /* 16 NOPs */
	#define ESPERA_T1L()                          /* 0 NOPs */
#else
	// -O3
	#define ESPERA_T0H()   NOP8 NOP4              /* 12 NOPs */
	#define ESPERA_T1H()   NOP16 NOP16 NOP8       /* 40 NOPs */
	#define ESPERA_T0L()   NOP16 NOP16            /* 32 NOPs */
	#define ESPERA_T1L()   NOP4                   /*  4 NOPs */
#endif

/* Retardos extra, ademas de lo que tarda hal_gpio_escribir (calibrar con -O3) */
#define ESPERA_T0H()   NOP8 NOP4                 /* alto de un 0: ~12 ciclos */
#define ESPERA_T1H()   NOP16 NOP16 NOP8          /* alto de un 1: ~40 ciclos */
#define ESPERA_T0L()   NOP16 NOP16               /* bajo de un 0: ~32 ciclos */
#define ESPERA_T1L()   NOP4                      /* bajo de un 1: ~4 ciclos  */

#define VUELTAS_RESET  20000u    /* >= 20000 ciclos = 312 us con cualquier optimizacion */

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
	for (k = 0; k < VUELTAS_RESET; k++) { __NOP(); }
	if (s_cb_fin != 0) s_cb_fin();
}
