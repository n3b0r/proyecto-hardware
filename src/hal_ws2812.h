
#ifndef HAL_WS2812_H
#define HAL_WS2812_H

#include <stdint.h>
#include "hal_gpio.h"

/** Funcion a la que avisa el HAL al terminar un envio. */
typedef void (*hal_ws2812_cb_t)(void);

/** Configura el pin de datos (a nivel bajo) y guarda el callback de fin. */
void hal_ws2812_iniciar(HAL_GPIO_PIN_T pin, hal_ws2812_cb_t cb_fin);

/**
 * Envia num_bytes bytes (3 por LED, orden GRB) y despues el reset.
 */
void hal_ws2812_enviar(const uint8_t *grb, uint32_t num_bytes);

#endif
