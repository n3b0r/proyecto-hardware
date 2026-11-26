/* *****************************************************************************
 * HAL de interrupciones externas para nRF52840
 *
 * Cada pin usa un canal GPIOTE (hay 8) en modo evento por flanco de bajada:
 * los botones del DK son activos a nivel bajo y no tienen pull-up externo,
 * asi que se activa el pull-up interno en PIN_CNF.
 * Para despertar de System OFF se usa la senyal DETECT: SENSE = Low en PIN_CNF.
 * Los valores de los campos son los del manual (6.9 GPIO y 6.10 GPIOTE).
 */
#include "nrf.h"
#include "hal_ext_int.h"

#define CANALES_GPIOTE        8u
#define CANAL_NINGUNO         CANALES_GPIOTE

/* PIN_CNF (6.9.2): DIR bit 0, INPUT bit 1, PULL bits 3..2, SENSE bits 17..16 */
#define PIN_CNF_ENTRADA_PULLUP  (3u << 2)          /* entrada, buffer conectado, pull-up */
#define PIN_CNF_SENSE_MASCARA   (3u << 16)
#define PIN_CNF_SENSE_BAJO      (3u << 16)

/* GPIOTE CONFIG (6.10.4): MODE bits 1..0, PSEL bits 12..8, POLARITY bits 17..16 */
#define GPIOTE_MODO_EVENTO      1u
#define GPIOTE_PSEL_POS         8u
#define GPIOTE_FLANCO_BAJADA    (2u << 16)

static hal_ext_int_cb_t s_callback = 0;
static uint32_t         s_pin_de_canal[CANALES_GPIOTE];
static uint32_t         s_canales_usados = 0;

/* Canal GPIOTE asignado al pin, o CANAL_NINGUNO */
static uint32_t canal_de_pin(HAL_GPIO_PIN_T pin){
	uint32_t c;
	for (c = 0; c < s_canales_usados; c++){
		if (s_pin_de_canal[c] == pin) return c;
	}
	return CANAL_NINGUNO;
}

/* RSI de GPIOTE: por cada canal con evento y habilitado, lo deshabilita y avisa */
void GPIOTE_IRQHandler(void){
	uint32_t c;
	for (c = 0; c < s_canales_usados; c++){
		if (NRF_GPIOTE->EVENTS_IN[c] != 0 && (NRF_GPIOTE->INTENSET & (1u << c)) != 0){
			NRF_GPIOTE->EVENTS_IN[c] = 0;
			(void)NRF_GPIOTE->EVENTS_IN[c];      /* asegurar que se ha escrito antes de salir */
			NRF_GPIOTE->INTENCLR = 1u << c;
			if (s_callback != 0) s_callback(s_pin_de_canal[c]);
		}
	}
}

// guardar callback y interrupciones apagadas
void hal_ext_int_iniciar(hal_ext_int_cb_t f_callback){
	s_callback = f_callback;
	s_canales_usados = 0;
	NRF_GPIOTE->INTENCLR = (1u << CANALES_GPIOTE) - 1u;
	NVIC_ClearPendingIRQ(GPIOTE_IRQn);
	NVIC_EnableIRQ(GPIOTE_IRQn);
}

/// preparar pin paa inerrumpir
bool hal_ext_int_config_pin(HAL_GPIO_PIN_T pin){
	uint32_t c = canal_de_pin(pin);

	if (c == CANAL_NINGUNO){
		if (s_canales_usados >= CANALES_GPIOTE || pin > 31u) return false;
		c = s_canales_usados++;
		s_pin_de_canal[c] = pin;
	}

	NRF_GPIOTE->INTENCLR = 1u << c;
	NRF_P0->PIN_CNF[pin] = PIN_CNF_ENTRADA_PULLUP;
	// vigilar el pin [pin] del canal c
	NRF_GPIOTE->CONFIG[c] = GPIOTE_MODO_EVENTO | (pin << GPIOTE_PSEL_POS) | GPIOTE_FLANCO_BAJADA;
	NRF_GPIOTE->EVENTS_IN[c] = 0; // borrar flag
	return true;
}

// borrar pendiente y enceder
void hal_ext_int_habilitar(HAL_GPIO_PIN_T pin){
	uint32_t c = canal_de_pin(pin);
	if (c == CANAL_NINGUNO) return;
	NRF_GPIOTE->EVENTS_IN[c] = 0;                      /* borrar pendiente */
	(void)NRF_GPIOTE->EVENTS_IN[c];
	NRF_GPIOTE->INTENSET = 1u << c;
}

// apagar pin
void hal_ext_int_deshabilitar(HAL_GPIO_PIN_T pin){
	uint32_t c = canal_de_pin(pin);
	if (c == CANAL_NINGUNO) return;
	NRF_GPIOTE->INTENCLR = 1u << c;
}

// true si esta pulsado
bool hal_ext_int_activa(HAL_GPIO_PIN_T pin){
	return (NRF_P0->IN & (1u << pin)) == 0;            /* activo a nivel bajo */
}

// poder desperatr a la placa
void hal_ext_int_habilitar_despertar(HAL_GPIO_PIN_T pin){
	NRF_P0->PIN_CNF[pin] = (NRF_P0->PIN_CNF[pin] & ~PIN_CNF_SENSE_MASCARA) | PIN_CNF_SENSE_BAJO;
}

// no poder desperatr a la placa
void hal_ext_int_deshabilitar_despertar(HAL_GPIO_PIN_T pin){
	NRF_P0->PIN_CNF[pin] &= ~PIN_CNF_SENSE_MASCARA;
}
