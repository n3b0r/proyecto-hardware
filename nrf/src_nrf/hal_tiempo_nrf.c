/* ****************************************************************************
 * P.H.2025: HAL GPIO para nRF52840 (v1)
 *
 * Implementa hal_gpio.h para el nRF52840.
 *
 * Funciona correctamente siempre y cuando se consulte al menos una vez cada 71,6 min
 * el contador, en caso contrario, se pierden vueltas.
 * Se corrige en la versión v2.
*/

#include "nrf.h"

#include "hal_tiempo.h"

#define TICKS_PER_US   1u            /* TIMER0 a 1 MHz: 1 tick = 1 us */
#define COUNTER_BITS   32u
#define COUNTER_MAX    (0xFFFFFFFFu)

static uint32_t s_ultimo_lo = 0;     /* ultima lectura del contador de 32 bits */
static uint32_t s_desbordes = 0;     /* veces que el contador ha dado la vuelta */

/* *****************************************************************************
 * Contador de tick sobre TIMER0 y devuelve sus parametros en out_info que es puntero.
 * Reloj del TIMER = 16 MHz / 2^PRESCALER. Con PRESCALER = 4 -> 1 MHz.
 */
void hal_tiempo_iniciar_tick(hal_tiempo_info_t *out_info){
	NRF_TIMER0->TASKS_STOP  = 1;
	NRF_TIMER0->MODE        = 0;     /* 0 = modo temporizador */
	NRF_TIMER0->BITMODE     = 3;     /* 3 = contador de 32 bits */
	NRF_TIMER0->PRESCALER   = 4;     /* 16 MHz / 2^4 = 1 MHz */
	NRF_TIMER0->TASKS_CLEAR = 1;     /* contador a 0 */

	s_ultimo_lo = 0;
	s_desbordes = 0;

	NRF_TIMER0->TASKS_START = 1;

	out_info->ticks_per_us = TICKS_PER_US;
	out_info->counter_bits = COUNTER_BITS;
	out_info->counter_max  = COUNTER_MAX;
}

/* *****************************************************************************
 * Ticks desde el arranque en 64 bits. Como el contador no se puede leer directamente,
 * hay que capturar el valor de CC[0]. Si contador es menor que el anterior, 
 * el contador ha dado la vuelta. Hay que llamarla al menos una vez cada 71 minutos 
 * para no perder ninguna.
 * PARA PRUEBAS!! Usar truco de cambiar BITMODE a 0 para no esperar 71 min.
 */
uint64_t hal_tiempo_actual_tick64(void){
	uint32_t lo;

	NRF_TIMER0->TASKS_CAPTURE[0] = 1;
	lo = NRF_TIMER0->CC[0];

	if (lo < s_ultimo_lo) s_desbordes++;
	s_ultimo_lo = lo;

	return (((uint64_t)s_desbordes) << 32) | lo;
}

/* *****************************************************************************
 * Esta función no la usamos en la P2 ya que blink_v2 hace espera activa. 
 * Se deja vacio para cumplir con la implementación de hal_tiempo.h y no tocarla.
 */
void hal_tiempo_reloj_periodico_tick(uint32_t periodo_en_tick, void (*funcion_callback_drv)()){
	(void)periodo_en_tick;
	(void)funcion_callback_drv;
}
