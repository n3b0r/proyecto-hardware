/* ***************************************************************************
 * P.H.2025: HAL de tiempo para nRF52840 (v2 con interrupción)
 *
 * Implementa hal_tiempo.h para el nRF52840 usando el TIMER0.
 *
 * Evolución de hal_tiempo_nrf v1, 
 * Ya no es necesario recoger el valor del contador dentro de la ventana de 71,6 min
 * para saber cuántas vueltas se han dado, guardamos el valor en s_desboders.
 * Cada vuelta de 71,6 min, incrementa s_desboders.
 *
 */

#include "nrf.h"

#include "hal_tiempo.h"

#define TICKS_PER_US   1u            /* TIMER0 a 1 MHz: 1 tick = 1 us */
#define COUNTER_BITS   32u
#define COUNTER_MAX    (0xFFFFFFFFu)

static volatile uint32_t s_desbordes = 0;   /* vueltas del contador, las cuenta la RSI(Rutina de Servicio de Interrupción) */

/* *****************************************************************************
 * Usamos la interrupción de TIMER0 para contar cuantas vueltas se dan. 
 * Salta cuando el contador pasa de 0xFFFFFFFF a 0 (COMPARE[1] con CC[1] = 0) 
 * y cuenta una vuelta mas
 */
void TIMER0_IRQHandler(void){
	if (NRF_TIMER0->EVENTS_COMPARE[1]){
		NRF_TIMER0->EVENTS_COMPARE[1] = 0;
		(void)NRF_TIMER0->EVENTS_COMPARE[1];   /* borramos antes de salir de la interrupción */
		s_desbordes++;
	}
}

/* *****************************************************************************
 * Arranca el contador sobre TIMER0 y devuelve sus parametros en out_info que es puntero.
 * Reloj del TIMER = 16 MHz / 2^PRESCALER. Con PRESCALER = 4 -> 1 MHz.
 * La diferencia con la versión 1 es que se genera una interrupcion en cada
 * vuelta con CC[1] = 0 para contar los desbordes.
 */
void hal_tiempo_iniciar_tick(hal_tiempo_info_t *out_info){
	NRF_TIMER0->TASKS_STOP  = 1;
	NRF_TIMER0->MODE        = 0;     /* 0 = modo temporizador */
	NRF_TIMER0->BITMODE     = 3;     /* 3 = contador de 32 bits */
	NRF_TIMER0->PRESCALER   = 4;     /* 16 MHz / 2^4 = 1 MHz */
	NRF_TIMER0->TASKS_CLEAR = 1;     /* contador a 0 */

	s_desbordes = 0;

	NRF_TIMER0->CC[1] = 0;                               /* compara con 0: vuelta del contador */
	NRF_TIMER0->EVENTS_COMPARE[1] = 0;
	NRF_TIMER0->INTENSET = TIMER_INTENSET_COMPARE1_Msk;  /* interrupcion en COMPARE[1] */
	NVIC_ClearPendingIRQ(TIMER0_IRQn);
	NVIC_EnableIRQ(TIMER0_IRQn);

	NRF_TIMER0->TASKS_START = 1;

	out_info->ticks_per_us = TICKS_PER_US;
	out_info->counter_bits = COUNTER_BITS;
	out_info->counter_max  = COUNTER_MAX;
}

/* *****************************************************************************
 * Gracias a la interrupción resuelve el problema de que aunque no se consulte el contador y se 
 * escape alguna vuelta, contamos las vueltas que ha habido reales para no perder ninguna. 
 * Ticks desde el arranque en 64 bits (misma idea que en LPC), leemos contador, luego vueltas, 
 * y volvemos a leer el contador. Si la segunda lectura es menor, ha habido vuelta entre medias y se
 * usa el numero de vueltas actualizado. El contador no se puede leer directamente, 
 * hay que capturar el valor en CC[0].
 * PARA PRUEBAS!! Usar truco de cambiar BITMODE a 0 para no esperar 71 min.
 */
uint64_t hal_tiempo_actual_tick64(void){
	uint32_t hi1, lo1, hi2, lo2;

	NRF_TIMER0->TASKS_CAPTURE[0] = 1;
	lo1 = NRF_TIMER0->CC[0];
	hi1 = s_desbordes;
	NRF_TIMER0->TASKS_CAPTURE[0] = 1;
	lo2 = NRF_TIMER0->CC[0];

	if (lo2 < lo1) {
		hi2 = s_desbordes;
		return (((uint64_t)hi2) << 32) | lo2;
	}
	return (((uint64_t)hi1) << 32) | lo2;
}

/* *****************************************************************************
 * Esta función no la usamos en la P2 ya que blink_v2 hace espera activa. 
 * Se deja vacio para cumplir con la implementación de hal_tiempo.h y no tocarla.
 */
void hal_tiempo_reloj_periodico_tick(uint32_t periodo_en_tick, void (*funcion_callback_drv)()){
	(void)periodo_en_tick;
	(void)funcion_callback_drv;
}
