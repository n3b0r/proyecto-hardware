/* *****************************************************************************
 * P.H.2025: Driver/Manejador de los temporizadores
 * suministra los servicios independientemente del hardware
 *
 * usa los servicos de hal_tiempo.h: 
 */
 
#include "drv_tiempo.h"
#include "hal_tiempo.h"

static hal_tiempo_info_t s_info;     /* parametros del contador hardware */
static uint32_t ticksPorMs;      /* ticks de hardware en 1 ms */

/**
 * nicializa el reloj y empieza a contar
 */
bool drv_tiempo_iniciar(void){
	hal_tiempo_iniciar_tick(&s_info);
	if (s_info.ticks_per_us == 0){
		return false;
	}
	ticksPorMs = s_info.ticks_per_us * 1000;
	return true;
}

/**
 * tiempo desde que se inicio el temporizador en microsegundos
 */
Tiempo_us_t drv_tiempo_actual_us(void){
	uint64_t total_ticks_fisicos = hal_tiempo_actual_tick64();
	Tiempo_us_t microsegundos_reales = total_ticks_fisicos / s_info.ticks_per_us;
    
   return microsegundos_reales;
}

/**
 * tiempo desde que se inicio el temporizador en milisegundos
 */
Tiempo_ms_t drv_tiempo_actual_ms(void){
    uint64_t total_ticks_fisicos = hal_tiempo_actual_tick64();
    Tiempo_ms_t milisegundos_reales = total_ticks_fisicos / ticksPorMs;
    
    return milisegundos_reales;
}
/**
 * retardo: esperar un cierto tiempo en milisegundos
 */
void drv_tiempo_esperar_ms(Tiempo_ms_t ms){
	Tiempo_ms_t hora_al_empezar = drv_tiempo_actual_ms();
  Tiempo_ms_t hora_actual = drv_tiempo_actual_ms();
  Tiempo_ms_t tiempo_que_ha_pasado = hora_actual - hora_al_empezar;

    /* Mientras no haya pasado el tiempo que queremos, nos quedamos en bucle */
	while (tiempo_que_ha_pasado < ms) { 
		hora_actual = drv_tiempo_actual_ms();
    tiempo_que_ha_pasado = hora_actual - hora_al_empezar;
	}
}

/**
 * esperar hasta un determinado tiempo (en ms), devuelve el tiempo actual
 */
Tiempo_ms_t drv_tiempo_esperar_hasta_ms(Tiempo_ms_t deadline_ms){
	
	Tiempo_ms_t hora_actual = drv_tiempo_actual_ms();  
  /* Mientras la hora actual sea menor que la hora de nuestra cita, seguimos esperando */
  while (hora_actual < deadline_ms) {
		hora_actual = drv_tiempo_actual_ms();
  }
  return hora_actual;
}

/** PARA EL V3 **/
/* Puntero a la función de callback de la aplicación (inicialmente nulo) */
static void (*s_callback_app)(uint32_t id, uint32_t ms) = 0;
/* Variable para almacenar el identificador del evento */
static uint32_t s_id_evento = 0;

/**
 * Callback interno: Se ejecuta en la Rutina de Servicio de Interrupción (RSI).
 * Comprueba si hay una función guardada y la invoca pasándole el ID y el tiempo actual.
 */
static void callback_periodico_interno(void) {
    if (s_callback_app != 0) {
        uint32_t tiempo_actual_ms = (uint32_t)drv_tiempo_actual_ms();
        s_callback_app(s_id_evento, tiempo_actual_ms);
    }
}

/**
 * Configura una tarea periódica cada ms milisegundos.
 * Precisión: 1 tick del hardware (62,5 ns en nRF a 16 MHz, 66,7 ns en LPC a 15 MHz).
 * Rango: el periodo en ticks es de 32 bits, máximo 2^32 ticks:
 *   nRF: 2^32 / 16000 ticks/ms = 268.435 ms (268 s)
 *   LPC: 2^32 / 15000 ticks/ms = 286.331 ms (286 s)
 * Si se pide un periodo mayor se limita al máximo.
 */
void drv_tiempo_periodico_ms(Tiempo_ms_t ms, void (*funcion_callback_app)(), uint32_t ID_evento) {
    
    /*Si el periodo es 0 paramos el temporizador */
    if (ms == 0) {
        hal_tiempo_reloj_periodico_tick(0, 0);
        return;
    }

    /*Guardamos la función del usuario y el id en variables estaticas */
    s_callback_app = (void (*)(uint32_t, uint32_t))funcion_callback_app;
    s_id_evento = ID_evento;

    /* Limitamos el periodo para que ms * ticksPorMs quepa en 32 bits */
    if (ms > (0xFFFFFFFFu / ticksPorMs)) {
        ms = 0xFFFFFFFFu / ticksPorMs;
    }

    /* Convertimos los ms solicitados a ticks fisicos del hardware */
    uint32_t ticks_totales = ms * ticksPorMs;
    /* Programamos la interrupción en la capa hal */
    hal_tiempo_reloj_periodico_tick(ticks_totales, callback_periodico_interno);
}
