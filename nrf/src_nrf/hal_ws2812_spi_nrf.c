/*
 * HAL de la tira WS2812B para nRF52840: SPIM + EasyDMA (no bloquea)
 *
 * El periferico SPI genera la senal por el pin MOSI y EasyDMA le va dando los
 * bytes desde la RAM, sin que la CPU intervenga. La CPU solo prepara el buffer,
 * arranca la transferencia y sigue con lo suyo; al terminar, la interrupcion
 * END llama a cb_fin (el callback del driver).
 * 
  * Codificacion: SPI a 8 MHz (1 bit SPI = 125 ns) y un byte SPI por cada bit
 * del WS2812 (1 byte = 8 x 125 ns = 1 us por bit):
 *   bit 0 -> 0xE0 = 11100000: alto 375 ns
 *   bit 1 -> 0xFC = 11111100: alto 750 ns 
 *
 * El SPIM deja MOSI un momento en alto antes del primer bit: el primer LED lo
 * sumaba a su primer bit (el MSB del verde) y se quedaba verde fijo. Por eso la
 * trama empieza tambien con un reset a 0, que aisla ese pulso de los datos.
 *
 * Memoria: 24 bytes por LED + 2 x 300 de reset (162 LEDs: 4488 B de RAM).
*/

#include "nrf.h"
#include "hal_ws2812.h"
#include "board.h"

#if LEDSTRIP_USA_SPI      // este HAL solo si board.h elige SPI

#define SPI_BIT_0     0xE0u          // un 0 del WS2812
#define SPI_BIT_1     0xFCu          // un 1 del WS2812
#define RESET_BYTES   300u           // 300 x 1 us a 0 = reset
#define BUF_BYTES     (RESET_BYTES + LEDSTRIP_NUM_LEDS * 24u + RESET_BYTES) // reset, 1 byte por bit, reset

// Buffer que lee EasyDMA. Tiene que estar en RAM (EasyDMA no lee de flash),
// por eso es una variable global y no una constante
static uint8_t         s_buf[BUF_BYTES];     // en RAM para EasyDMA 
static hal_ws2812_cb_t s_cb_fin = 0;

void hal_ws2812_iniciar(HAL_GPIO_PIN_T pin, hal_ws2812_cb_t cb_fin){
	s_cb_fin = cb_fin;

	// Pin de datos como salida a 0 mientras el SPI no transmite 
	hal_gpio_sentido(pin, HAL_GPIO_PIN_DIR_OUTPUT);
	hal_gpio_escribir(pin, 0);

	NRF_SPIM2->PSEL.MOSI  = pin;
	NRF_SPIM2->PSEL.SCK   = LEDSTRIP_SCK_PIN;
	NRF_SPIM2->PSEL.MISO  = 0xFFFFFFFFu;     // no se recibe nada
	NRF_SPIM2->FREQUENCY  = SPIM_FREQUENCY_FREQUENCY_M8;
	NRF_SPIM2->CONFIG     = 0;               // MSB primero, modo 0 
	NRF_SPIM2->RXD.MAXCNT = 0;
	NRF_SPIM2->ENABLE     = SPIM_ENABLE_ENABLE_Enabled;

	NRF_SPIM2->EVENTS_END = 0;      // borrar posible event antiguo
	NRF_SPIM2->INTENSET   = SPIM_INTENSET_END_Msk;   // interrupcion al terminar 
	NVIC_EnableIRQ(SPIM2_SPIS2_SPI2_IRQn);
}

void hal_ws2812_enviar(const uint8_t *grb, uint32_t num_bytes){
	uint32_t i, k = RESET_BYTES;        // k: posicion actual de s_buf; el reset inicial ya esta a 0 (global) y no se toca
	uint8_t  bit;

	// cada bit del WS2812 pasa a ser un byte SPI
	for (i = 0; i < num_bytes; i++){
		for (bit = 0x80u; bit != 0u; bit >>= 1){
			s_buf[k++] = (grb[i] & bit) ? SPI_BIT_1 : SPI_BIT_0;
		}
	}
	for (i = 0; i < RESET_BYTES; i++) {
        s_buf[k++] = 0;
    }

	// EasyDMA lee s_buf y el SPI lo envia
	NRF_SPIM2->TXD.PTR     = (uint32_t)s_buf;
	NRF_SPIM2->TXD.MAXCNT  = k;
	NRF_SPIM2->EVENTS_END  = 0;
	NRF_SPIM2->TASKS_START = 1;
}

// Fin de la transferencia, avisar al driver
void SPIM2_SPIS2_SPI2_IRQHandler(void){
	if (NRF_SPIM2->EVENTS_END){
		NRF_SPIM2->EVENTS_END = 0;
		if (s_cb_fin != 0) s_cb_fin();
	}
}

#else
typedef int hal_ws2812_spi_vacio_t;    // evita el aviso de fichero vacio
#endif
