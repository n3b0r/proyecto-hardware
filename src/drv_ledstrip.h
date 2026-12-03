/* *****************************************************************************
 * Driver de la tira de LEDs (drv_ledstrip), independiente del hardware
 *
 * La aplicacion pinta la pista como un vector de indices de color (uint8_t,
 * uno por LED). El driver:
 *   1. traduce cada indice a RGB con la paleta (LUT de 256 entradas),
 *   2. aplica el brillo global (sin tocar la paleta),
 *   3. lo guarda en su framebuffer en orden GRB (el del WS2812B),
 *   4. se lo pasa al HAL (hal_ws2812) para que lo envie.
 *
 *   app (indices) --> drv_ledstrip (paleta, brillo, framebuffer) --> hal_ws2812 --> tira
 *
 * Paleta: indice 0 = negro y 255 = blanco, fijos. 1..254 configurables
 * (empiezan en negro: cada aplicacion carga sus colores).
 *
 * Longitud y pin: LEDSTRIP_NUM_LEDS (como mucho DRV_LEDSTRIP_MAX_LEDS) y
 * LEDSTRIP_PIN en board.h.
 */
 
#ifndef DRV_LEDSTRIP_H
#define DRV_LEDSTRIP_H

#include <stdint.h>
#include <stdbool.h>
#include "rt_evento_t.h"

#include "config.h"      // activa DRV_LEDSTRIP_TEST en MODO_TESTS

#define COLOR_NEGRO   0u
#define COLOR_BLANCO  255u

#define DRV_LEDSTRIP_MAX_LEDS  162u   // tira mas larga (maqueta grande): la app puede dimensionar con esto

/** Funcion para avisar del fin de envio (normalmente rt_FIFO_encolar). */
typedef void (*drv_ledstrip_cb_t)(uint32_t ID_evento, uint32_t auxData);

/**
 * Inicia el driver y el HAL, pone la paleta a negro (salvo el 255, blanco),
 * brillo maximo y apaga la tira. Al acabar cada envio llama a cb(ev_fin, 0);
 * con ev_VOID no avisa. Devuelve el numero de LEDs de la tira.
 */
uint32_t drv_ledstrip_iniciar(drv_ledstrip_cb_t cb, EVENTO_T ev_fin);

/** Cambia el color de un indice (el 0 y el 255 no se pueden cambiar). */
void drv_ledstrip_paleta(uint8_t indice, uint8_t r, uint8_t g, uint8_t b);

/** Brillo global 0..255 (255 = colores tal cual). No modifica la paleta. */
void drv_ledstrip_brillo(uint8_t brillo);

/**
 * Convierte los indices (uno por LED) y los envia a la tira. No espera: si el
 * envio anterior no ha terminado devuelve false y este fotograma se descarta.
 * Copia los datos, asi que la aplicacion puede cambiar su vector al volver.
 */
bool drv_ledstrip_mostrar(const uint8_t *indices);

/**
 * Apaga la tira y no vuelve hasta que el envio ha salido entero (como mucho
 * dos envios, ~9 ms con 162 LEDs). Para antes de dormir: el System OFF
 * cortaria un envio por DMA a medias. Necesita las IRQ habilitadas.
 */
void drv_ledstrip_apagar(void);

#ifdef DRV_LEDSTRIP_TEST
/** 0 si todo OK o mascara de bits con los chequeos fallidos (ver drv_ledstrip_test.c). */
uint32_t drv_ledstrip_test(void);
#endif

#endif
