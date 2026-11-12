/* *****************************************************************************
 * HAL de interrupciones externas (botones)
 *
 * Abstrae las lineas de interrupcion externa asociadas a pines:
 *   - LPC2105: EINT0 (P0.16), EINT1 (P0.14), EINT2 (P0.15), por nivel bajo.
 *   - nRF52840: un canal GPIOTE por pin, por flanco de bajada, con pull-up.
 * Al saltar la interrupcion de un pin la RSI la deshabilita (para que una
 * pulsacion larga o los rebotes no generen mas interrupciones) y avisa al
 * driver con el callback, en modo IRQ. El driver la vuelve a habilitar cuando
 * ha terminado de gestionar la pulsacion.
 * Tambien prepara los pines para despertar al procesador del modo dormir.
 */
#ifndef HAL_EXT_INT_H
#define HAL_EXT_INT_H

#include <stdint.h>
#include <stdbool.h>
#include "hal_gpio.h"

/** Funcion a la que avisa la RSI, con el pin que ha interrumpido. */
typedef void (*hal_ext_int_cb_t)(uint32_t pin);

/** Guarda el callback de la RSI y prepara el controlador de interrupciones. */
void hal_ext_int_iniciar(hal_ext_int_cb_t f_callback);

/**
 * Configura el pin como entrada de interrupcion externa, deshabilitada.
 * Devuelve false si el pin no puede usarse como interrupcion externa.
 */
bool hal_ext_int_config_pin(HAL_GPIO_PIN_T pin);

/** Borra la interrupcion pendiente del pin y la habilita. */
void hal_ext_int_habilitar(HAL_GPIO_PIN_T pin);

/** Deshabilita la interrupcion del pin. */
void hal_ext_int_deshabilitar(HAL_GPIO_PIN_T pin);

/** true mientras el pin esta en su nivel activo (boton pulsado). */
bool hal_ext_int_activa(HAL_GPIO_PIN_T pin);

/** Permite que el pin despierte al procesador del modo dormir. */
void hal_ext_int_habilitar_despertar(HAL_GPIO_PIN_T pin);

/** Impide que el pin despierte al procesador del modo dormir. */
void hal_ext_int_deshabilitar_despertar(HAL_GPIO_PIN_T pin);

#endif
