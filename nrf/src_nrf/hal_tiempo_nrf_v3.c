/* *************************
 * P.H.2025: HAL de tiempo para nRF52840 (v2 con interrupción)
 *
 * Implementa hal_tiempo.h para el nRF52840 usando el TIMER0.
 *
 * Evolución de hal_tiempo_nrf v1, 
 * Ya no es necesario recoger el valor del contador dentro de la ventana de 268 s
 * para saber cuántas vueltas se han dado, guardamos el valor en s_desboders.
 * Cada vuelta de 268 s, incrementa s_desboders.
 *
 */

#include "nrf.h"

#include "hal_tiempo.h"

#define TICKS_PER_US   16u           /* TIMER0 a 16 MHz: 16 ticks = 1 us */
#define COUNTER_BITS   32u
#define COUNTER_MAX    (0xFFFFFFFFu)

static volatile uint32_t s_desbordes = 0;   /* vueltas del contador, las cuenta la RSI(Rutina de Servicio de Interrupción) */

/* ***************************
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

/* ***************************
 * Arranca el contador sobre TIMER0 y devuelve sus parametros en out_info que es puntero.
 * Reloj del TIMER = 16 MHz / 2^PRESCALER. Con PRESCALER = 0 -> 16 MHz (máxima precisión).
 * La diferencia con la versión 1 es que se genera una interrupcion en cada
 * vuelta con CC[1] = 0 para contar los desbordes.
 */
void hal_tiempo_iniciar_tick(hal_tiempo_info_t *out_info){
	NRF_TIMER0->TASKS_STOP  = 1;
	NRF_TIMER0->MODE        = 0;     /* 0 = modo temporizador */
	NRF_TIMER0->BITMODE     = 3;     /* 3 = contador de 32 bits */
	NRF_TIMER0->PRESCALER   = 0;     /* 16 MHz / 2^0 = 16 MHz */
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

/* ***************************
 * Gracias a la interrupción resuelve el problema de que aunque no se consulte el contador y se 
 * escape alguna vuelta, contamos las vueltas que ha habido reales para no perder ninguna. 
 * Ticks desde el arranque en 64 bits (misma idea que en LPC), leemos vueltas y contador
 * con las interrupciones deshabilitadas. Si el evento de vuelta sigue pendiente (la RSI aún
 * no lo ha contado) y el contador es pequeño, sumamos esa vuelta. El contador no se puede
 * leer directamente, hay que capturar el valor en CC[0].
 * PARA PRUEBAS!! Usar truco de cambiar BITMODE a 0 y COUNTER_BITS/COUNTER_MAX a 16 bits
 * para no esperar 268 s.
 */

/* ***************************
 * Gracias a la interrupción resuelve el problema de que aunque no se consulte el contador y se 
 * escape alguna vuelta, contamos las vueltas que ha habido reales para no perder ninguna. 
 * Ticks desde el arranque en 64 bits (misma idea que en LPC): 
 *   tiempo = hi (vueltas, s_desbordes) en la parte alta | lo (contador TIMER0) en la parte baja
 * Como un reloj de horas (hi) y minutos (lo): si son las 9:59, leemos la hora (9) y al leer
 * los minutos ya son las 10:00 (00), obtendríamos 9:00 y el tiempo iría hacia atrás.
 * Aquí pasa igual: el contador vuelve a 0 pero la RSI tarda en incrementar s_desbordes
 * (o no puede entrar si nos llaman desde otra RSI).
 * Solución:
 *  1. Deshabilitamos interrupciones (guardando PRIMASK) para que hi no cambie mientras leemos.
 *  2. Leemos hi y capturamos lo (el contador no se lee directamente, se captura en CC[0]).
 *  3. Si EVENTS_COMPARE[1] sigue activo, hay una vuelta que la RSI aún no ha contado:
 *     - lo pequeño (< mitad): capturado después de la vuelta -> hi se ha quedado corto, hi++
 *     - lo grande: capturado justo antes de la vuelta -> hi es correcto
 *     Solo corregimos la copia local hi; s_desbordes lo incrementa la RSI al salir.
 *  4. Restauramos PRIMASK como estaba (no __enable_irq) para poder llamarla también
 *     desde una RSI o zona con interrupciones ya deshabilitadas.
 * PARA PRUEBAS!! Usar truco de cambiar BITMODE a 0 y COUNTER_BITS/COUNTER_MAX a 16 bits
 * para no esperar 268 s.
 */
 
uint64_t hal_tiempo_actual_tick64(void){
	uint32_t primask = __get_PRIMASK();   /* para poder llamarla también desde una RSI */
	uint32_t hi, lo;

	__disable_irq();
	hi = s_desbordes;
	NRF_TIMER0->TASKS_CAPTURE[0] = 1;
	lo = NRF_TIMER0->CC[0];
	if (NRF_TIMER0->EVENTS_COMPARE[1] && (lo < (COUNTER_MAX / 2u))) {
		hi++;                              /* vuelta pendiente de contar por la RSI */
	}
	__set_PRIMASK(primask);

	return (((uint64_t)hi) << COUNTER_BITS) | lo;
}

/* ***************************
 * Esta función no la usamos en la P2 ya que blink_v2 hace espera activa. 
 * Se deja vacio para cumplir con la implementación de hal_tiempo.h y no tocarla.
 */
/* ---- Reloj periódico con TIMER1 ------------------------------------------ */
static void (*s_cb_periodico)() = 0;   /* función del driver a llamar desde la RSI */

/* *****************************************************************************
 * RSI del TIMER1: salta cada periodo (COMPARE[0]) y llama al callback del driver
 */
void TIMER1_IRQHandler(void){
	if (NRF_TIMER1->EVENTS_COMPARE[0]){
		NRF_TIMER1->EVENTS_COMPARE[0] = 0;
		(void)NRF_TIMER1->EVENTS_COMPARE[0];   /* borramos antes de salir de la interrupción */
		if (s_cb_periodico) s_cb_periodico();
	}
}

/* *****************************************************************************
 * Programa TIMER1 para llamar a funcion_callback_drv cada periodo_en_tick.
 * Misma frecuencia que el tick (16 MHz, 32 bits): drv_tiempo usa los mismos ticks.
 * Con el atajo COMPARE0 -> CLEAR el contador vuelve a 0 al llegar a CC[0], sin deriva.
 * Precisión 62,5 ns, rango hasta 2^32 ticks = 268 s. Si el periodo es 0 se para.
 */
void hal_tiempo_reloj_periodico_tick(uint32_t periodo_en_tick, void (*funcion_callback_drv)()){
	NRF_TIMER1->TASKS_STOP = 1;                          /* parar antes de reconfigurar */
	NRF_TIMER1->INTENCLR   = TIMER_INTENCLR_COMPARE0_Msk;
	NVIC_DisableIRQ(TIMER1_IRQn);

	s_cb_periodico = funcion_callback_drv;
	if (periodo_en_tick == 0 || funcion_callback_drv == 0) return;   /* periodo 0: parado */

	NRF_TIMER1->MODE        = 0;     /* 0 = modo temporizador */
	NRF_TIMER1->BITMODE     = 3;     /* 3 = contador de 32 bits */
	NRF_TIMER1->PRESCALER   = 0;     /* 16 MHz / 2^0 = 16 MHz */
	NRF_TIMER1->TASKS_CLEAR = 1;     /* contador a 0 */

	NRF_TIMER1->CC[0]  = periodo_en_tick;                 /* periodo en ticks */
	NRF_TIMER1->SHORTS = TIMER_SHORTS_COMPARE0_CLEAR_Msk; /* al llegar a CC[0] vuelve a 0 */
	NRF_TIMER1->EVENTS_COMPARE[0] = 0;
	NRF_TIMER1->INTENSET = TIMER_INTENSET_COMPARE0_Msk;   /* interrupción en COMPARE[0] */
	NVIC_ClearPendingIRQ(TIMER1_IRQn);
	NVIC_EnableIRQ(TIMER1_IRQn);

	NRF_TIMER1->TASKS_START = 1;
}

