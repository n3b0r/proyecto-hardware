/* *****************************************************************************
 * Bit Counter-Strike (practica 4)
 *
 * Maquina de estados con dos estados, movida por dos eventos: la alarma del
 * juego (ev_alarma, una sola alarma que se reprograma) y la pulsacion de un
 * boton (ev_pulsar, auxData = numero de boton).
 *
 *   e_espera   --alarma-->            enciende el siguiente LED de la secuencia,
 *                                     programa el tiempo de reaccion -> e_objetivo
 *   e_objetivo --boton correcto-->    acierto: punto y menos tiempo  -> e_espera
 *   e_objetivo --boton incorrecto
 *                o alarma-->          fallo: todos los LEDs encendidos durante
 *                                     la espera, dificultad inicial  -> e_espera
 *
 * Las pulsaciones en e_espera se ignoran. Dormir por inactividad lo hace rt_GE.
 */
#include <stdint.h>
#include <stdbool.h>

#include "app_juego.h"
#include "drv_leds.h"
#include "drv_botones.h"
#include "rt_GE.h"
#include "rt_fifo.h"
#include "svc_GE.h"
#include "svc_alarma.h"

/* Tiempos del juego (ms) */
#define T_ESPERA_MS             1000u   /* entre un LED y el siguiente */
#define T_REACCION_INICIAL_MS   1500u   /* tiempo para pulsar al empezar */
#define T_REACCION_PASO_MS       100u   /* lo que se reduce con cada acierto */
#define T_REACCION_MIN_MS        400u   /* tiempo minimo para pulsar */

#define PRIORIDAD_JUEGO  1u             /* despues de drv_botones, antes que rt_GE */

typedef enum {
	e_espera,       /* LEDs apagados (o todos encendidos tras un fallo) */
	e_objetivo      /* un LED encendido, esperando su boton */
} ESTADO_JUEGO_T;

/* Orden en el que se encienden los LEDs; con menos de 4 pares se ajusta */
static const uint8_t s_secuencia[] = { 1, 3, 2, 4, 2, 1, 4, 3 };
#define SECUENCIA_LONGITUD  (sizeof(s_secuencia) / sizeof(s_secuencia[0]))

static ESTADO_JUEGO_T    s_estado = e_espera;
static EVENTO_T          s_ev_pulsar = ev_VOID;
static EVENTO_T          s_ev_alarma = ev_VOID;
static uint32_t          s_num_pares = 0;          /* pares LED-boton en juego */
static uint32_t          s_pos_secuencia = 0;
static uint32_t          s_objetivo = 0;           /* LED/boton actual (1..s_num_pares) */
static uint32_t          s_t_reaccion_ms = T_REACCION_INICIAL_MS;
static volatile uint32_t s_puntos = 0;             /* para verlo en el depurador */

/* Pone todos los LEDs en el estado indicado y devuelve cuantos hay
 * (drv_led_establecer devuelve 0 al pasarse del ultimo) */
static uint32_t todos_los_leds(LED_status_t estado){
	LED_id_t id = 1;
	while (drv_led_establecer(id, estado)) id++;
	return (uint32_t)(id - 1u);
}

static void apagar_leds(void){
	(void)todos_los_leds(LED_OFF);
}

static void programar_alarma(uint32_t ms){
	svc_alarma_activar(svc_alarma_codificar(false, ms, 0), s_ev_alarma, 0);
}

/* Siguiente LED de la secuencia, sin repetir el anterior */
static uint32_t siguiente_objetivo(void){
	uint32_t led;
	do {
		led = ((s_secuencia[s_pos_secuencia] - 1u) % s_num_pares) + 1u;
		s_pos_secuencia = (s_pos_secuencia + 1u) % SECUENCIA_LONGITUD;
	} while (led == s_objetivo && s_num_pares > 1u);
	return led;
}

/* Pasa a la espera entre LEDs; tras un fallo, con todos los LEDs encendidos */
static void entrar_espera(bool tras_fallo){
	(void)todos_los_leds(tras_fallo ? LED_ON : LED_OFF);
	programar_alarma(T_ESPERA_MS);
	s_estado = e_espera;
}

static void acierto(void){
	s_puntos++;
	if (s_t_reaccion_ms >= T_REACCION_MIN_MS + T_REACCION_PASO_MS){
		s_t_reaccion_ms -= T_REACCION_PASO_MS;
	} else {
		s_t_reaccion_ms = T_REACCION_MIN_MS;
	}
	entrar_espera(false);
}

static void fallo(void){
	s_puntos = 0;
	s_t_reaccion_ms = T_REACCION_INICIAL_MS;
	entrar_espera(true);
}

/* Tarea del juego, suscrita a la alarma del juego y a las pulsaciones */
static void juego_tratar(EVENTO_T ID_evento, uint32_t auxData){
	if (ID_evento == s_ev_alarma){
		if (s_estado == e_espera){
			apagar_leds();
			s_objetivo = siguiente_objetivo();
			(void)drv_led_establecer((LED_id_t)s_objetivo, LED_ON);
			programar_alarma(s_t_reaccion_ms);
			s_estado = e_objetivo;
		} else {
			fallo();                         /* se acabo el tiempo */
		}
	} else if (ID_evento == s_ev_pulsar && s_estado == e_objetivo){
		if (auxData == s_objetivo){
			acierto();
		} else {
			fallo();                         /* boton equivocado */
		}
	}
}

void app_juego_ejecutar(void){
	uint32_t num_leds, num_botones;

	rt_GE_iniciar(apagar_leds);

	/* Botones: cada pulsacion es actividad del usuario y llega al juego */
	s_ev_pulsar = svc_GE_reservar_ID();
	num_botones = drv_botones_iniciar(rt_FIFO_encolar, s_ev_pulsar);
	(void)rt_GE_registrar_evento_usuario(s_ev_pulsar);
	(void)svc_GE_suscribir(s_ev_pulsar, PRIORIDAD_JUEGO, juego_tratar);

	s_ev_alarma = svc_GE_reservar_ID();
	(void)svc_GE_suscribir(s_ev_alarma, PRIORIDAD_JUEGO, juego_tratar);

	num_leds = todos_los_leds(LED_OFF);
	s_num_pares = (num_leds < num_botones) ? num_leds : num_botones;
	if (s_num_pares == 0) return;

	s_puntos = 0;
	s_objetivo = 0;
	s_pos_secuencia = 0;
	s_t_reaccion_ms = T_REACCION_INICIAL_MS;
	entrar_espera(false);

	rt_GE_lanzador();                            /* no retorna */
}
