/* *****************************************************************************
 * Carrera de coches sobre la tira de LEDs. Cada jugador tiene un boton y un
 * color (1 rojo, 2 verde, 3 azul, 4 amarillo). gana el primero que completa VUELTAS_META vueltas.
 *
 * Maquina de estados (una sola tarea, juego_tratar, como en la P4):
 *
 *   e_inicio -----timeout------> e_esperando
 *   e_esperando --pulsacion larga--> se apunta el jugador (reinicia los 5 s)
 *   e_esperando --timeout 5 s (>= 1 jugador)--> e_cuenta_atras
 *   e_cuenta_atras --3 timeouts (rojo, amarillo, verde)--> e_carrera
 *   e_carrera --alguien completa las vueltas, o nadie pulsa en
 *               T_ABANDONO_MS (gana el mas adelantado)--> e_fin
 *   e_fin -----timeout------> e_esperando (jugadores a cero)
 */
#include <stdint.h>
#include <stdbool.h>

#include "app_p5.h"
#include "config.h"
#include "drv_botones.h"
#include "rt_GE.h"
#include "rt_fifo.h"
#include "svc_GE.h"
#include "svc_alarma.h"
#include "drv_ledstrip.h"
#include "rt_estadisticas.h"

#define MAX_JUGADORES   4u				// num max de jugadores ( 4 coches )
#define PISTA_MAX       DRV_LEDSTRIP_MAX_LEDS     // tira más larga

typedef struct {
	bool     juega;  		    // true es que juega esta partida 
	bool     pulsando;      // contando la pulsación larga para jugar
	uint32_t t_pulsado_ms;  // cuánto lleva pulsado
	uint32_t pos;           // posición en la pista
	uint32_t vueltas;
} JUGADOR_T;

typedef enum {
	e_inicio,
	e_esperando,
	e_cuenta_atras,
	e_carrera,
	e_fin
} ESTADOS;

static ESTADOS					 s_estado = e_inicio;
static JUGADOR_T      s_jug[MAX_JUGADORES];		// un hueco por jugador
static uint32_t       s_num_jugadores;   	// numero de botones (4 en nrf y 3 en lpc)
static uint32_t       s_num_leds;        	// lo devuelve drv_ledstrip_iniciar 
static uint8_t        s_pista[PISTA_MAX];	// indices de color
static uint32_t       s_paso_cuenta;     	// 0, 1, 2 en la cuenta atras
static uint32_t       s_ticks_sin_pulsar;	// para detectar abandono
static bool           s_repintar;        	// s_pista tiene cambios sin enviar a la tira

static EVENTO_T  s_ev_pulsar  = ev_VOID;
static EVENTO_T  s_ev_tick    = ev_VOID;
static EVENTO_T  s_ev_timeout = ev_VOID;

#define T_TICK_MS            20u
#define T_BIENVENIDA_MS    2000u
#define T_ESPERA_INICIO_MS 5000u     // sin nuevos jugadores -> empieza 
#define T_PULSACION_LARGA  1000u     // para apuntarse a la carrera
#define T_PASO_CUENTA_MS   1000u			// cuenta atras
#define T_FIN_MS           5000u			// el tiempo que esta la pista del color del led del ganador
#define T_ABANDONO_MS     10000u     // nadie pulsa en la carrera -> fin 
#define VUELTAS_META          3u
#define BRILLO              40u

#define PRIORIDAD_JUEGO      1u				// depues de los botones y antes que rt_GE

#define COLOR_ROJO           1u     // el jugador j usa el color j + 1
#define COLOR_VERDE          2u
#define COLOR_AZUL           3u
#define COLOR_AMARILLO       4u

/////////////////////////////////
////// AUXILIARES ///////////////
/////////////////////////////////

static void programar_timeout(uint32_t ms){
	svc_alarma_activar(svc_alarma_codificar(false, ms, 0), s_ev_timeout, 0);
}

// envia s_pista; si la tira esta ocupada (envio SPI en curso) se reintenta en el siguiente tick
static void enviar(void){
	s_repintar = !drv_ledstrip_mostrar(s_pista);
}

// pintar la pista; se envia en el siguiente tick, asi como mucho hay un fotograma cada T_TICK_MS
static void pintar(void){
	uint32_t i, j;
	for (i = 0; i < s_num_leds; i++) s_pista[i] = COLOR_NEGRO;
	for (j = 0; j < s_num_jugadores; j++){
		if (s_jug[j].juega) s_pista[s_jug[j].pos] = (uint8_t)(j + 1u);
	}
	s_repintar = true;
}

// pinta toda la pista del color que se le pase
static void pintar_todo(uint8_t color){
	uint32_t i;
	for (i = 0; i < s_num_leds; i++) s_pista[i] = color;
	enviar();
}

// pinta a los jugadores en la salida( al principio del juego)
static void pintar_jugadores(void){
	uint32_t i, j;
	for (i = 0; i < s_num_leds; i++) s_pista[i] = COLOR_NEGRO;
	for (j = 0; j < s_num_jugadores && j < s_num_leds; j++){
		if (s_jug[j].juega) s_pista[j] = (uint8_t)(j + 1u);
	}
	enviar();
}

// distancia total recorrida
static uint32_t distancia(uint32_t j){
	return s_jug[j].vueltas * s_num_leds + s_jug[j].pos;
}

static uint32_t primer_coche(void){
	uint32_t j;
	uint32_t mejor = 0;
	bool hay = false;
	for (j = 0; j < s_num_jugadores; j++){
		if (s_jug[j].juega && (!hay || distancia(j) > distancia(mejor))){
			mejor = j;
			hay = true;
		}
	}
	return mejor;
}

// devuelve el num de jugadores
static uint32_t num_jugadores(void){
	uint32_t j, n = 0;
	for (j = 0; j < s_num_jugadores; j++){
		if (s_jug[j].juega) n++;
	}
	return n;
}

// reset de los coches de los jugadores
static void reiniciar_jugadores(void){
	uint32_t j;
	for (j = 0; j < MAX_JUGADORES; j++){
		s_jug[j].juega = false;
		s_jug[j].pulsando = false;
		s_jug[j].t_pulsado_ms = 0;
		s_jug[j].pos = 0;
		s_jug[j].vueltas = 0;
	}
}

/////////////////////////
//// ESTADOS ////////////
/////////////////////////

// inicio del juego, pone pista en blanco, depues de T_BIENVENIDA_MS (2s) pasa a e_esperando
static void entrar_e_inicio(void){
	s_estado = e_inicio;
	pintar_todo(COLOR_BLANCO);
	programar_timeout(T_BIENVENIDA_MS);
}

// borra los jugadores de partidas anterirores y deja la pista vacia, si se apreta un boton más de 1s se apunta el jugador,
// si ya ahy jugadores y no se apunta nadie más en 5s, empieza la carrera.
static void entrar_e_esperando(void){
	s_estado = e_esperando;
	reiniciar_jugadores();
	pintar_jugadores();
	programar_timeout(0);
}

// entra en cuenta atrás para emepzar la carrera, usando los colores del semaforo 
// (rojo , amarillo  verde), depues del verde empieza la partida
static void entrar_e_cuenta_atras(void){
	s_estado = e_cuenta_atras;
	s_paso_cuenta = 0;
	pintar_todo(COLOR_ROJO);
	programar_timeout(T_PASO_CUENTA_MS);
}

// pone todos los coches en la salida
static void entrar_e_carrera(void){
	uint32_t j;
	s_estado = e_carrera;
	rt_estadisticas_reiniciar();             // metricas (RF5) de esta carrera
	for (j = 0; j < s_num_jugadores; j++){
		s_jug[j].pos = 0;
		s_jug[j].vueltas = 0;
	}
	s_ticks_sin_pulsar = 0;
	pintar();
}

// pone la tira del color del ganador
static void entrar_e_fin(uint32_t ganador){
	s_estado = e_fin;
	rt_estadisticas_cerrar();                // quedan en rt_estadisticas_ultimo
	pintar_todo((uint8_t)(ganador + 1u));   // pinta todo del color del jugador
	programar_timeout(T_FIN_MS);
}

//////////////////////////////////////
//// FUNCIONES DEL JUEGO ////////////
////////////////////////////////////

// pulsacion para apuntarse como jugador
static void tick_esperando(void){
	uint32_t j;
	for (j = 0; j < s_num_jugadores; j++){
		if (!s_jug[j].pulsando) continue;
		if (!drv_botones_pulsado(j + 1u)){        // lo ha soltado antes de tiempo
			s_jug[j].pulsando = false;
			continue;
		}
		s_jug[j].t_pulsado_ms += T_TICK_MS;
		if (s_jug[j].t_pulsado_ms >= T_PULSACION_LARGA){
			s_jug[j].pulsando = false;
			s_jug[j].juega = true;
			pintar_jugadores();
			programar_timeout(T_ESPERA_INICIO_MS); // 5s sin nuevos -> empieza
		}
	}
}

static void tick_carrera(void){
	s_ticks_sin_pulsar++;
	if (s_ticks_sin_pulsar >= (T_ABANDONO_MS / T_TICK_MS)){
		entrar_e_fin(primer_coche());          // abandono > gana el que va primero
	}
}

static void	juego_tratar(EVENTO_T id, uint32_t aux){
	uint32_t j;					// indice del jugador
	if (id == s_ev_tick && s_repintar) enviar();   // fotograma pendiente
	switch (s_estado){
	
		case e_inicio:
			if (id == s_ev_timeout){
				entrar_e_esperando();
			}
			break;
		
		case e_esperando:
			if (id == s_ev_pulsar && aux >= 1u && aux <= s_num_jugadores){
				j = aux - 1u;
				if (!s_jug[j].juega){						// si no esta jugando
					s_jug[j].pulsando = true;			// contar cuanto mantiene el boton
					s_jug[j].t_pulsado_ms = 0;		
				}
			} else if(id == s_ev_tick){
				tick_esperando();				// cuenta pulsaciones largas
			} else if (id == s_ev_timeout && num_jugadores() > 0u){
				entrar_e_cuenta_atras();		// si nadie mas en 5s -> empieza
			}
			break;
			
		case e_cuenta_atras:
			if (id == s_ev_timeout){
				s_paso_cuenta++;
				if (s_paso_cuenta == 1u){
					pintar_todo(COLOR_AMARILLO);
					programar_timeout(T_PASO_CUENTA_MS);
				} else if ( s_paso_cuenta == 2u){
					pintar_todo(COLOR_VERDE);
					programar_timeout(T_PASO_CUENTA_MS);
				}else {
					entrar_e_carrera();		// tras el verde empieza la carrera
				}
			}
			break;
		
		case e_carrera:
			if (id == s_ev_pulsar && aux >= 1u && aux <= s_num_jugadores){
				j = aux - 1u;
				if (s_jug[j].juega){
					s_ticks_sin_pulsar = 0;
					s_jug[j].pos++;                       // una pulsacion = un LED
					if (s_jug[j].pos >= s_num_leds){      // vuelta completa
						s_jug[j].pos = 0;
						s_jug[j].vueltas++;
					}
					if (s_jug[j].vueltas >= VUELTAS_META){
						entrar_e_fin(j);                  // el primero que llega gana
					} else {
						pintar();
					}
				}
			} else if (id == s_ev_tick){
				tick_carrera();		
			}
			break;
			
			
		case e_fin:
			if (id == s_ev_timeout) entrar_e_esperando();
			break;
			
		default:
			break;
	}
}

void app_p5_ejecutar(void){
	uint32_t num_botones;
	
	// antes de dormir apaga la tira (espera a que el envio termine)
	rt_GE_iniciar(drv_ledstrip_apagar);
	
	// botones
	s_ev_pulsar = svc_GE_reservar_ID();
	num_botones = drv_botones_iniciar(rt_FIFO_encolar, s_ev_pulsar);
	(void)rt_GE_registrar_evento_usuario(s_ev_pulsar);
	(void)svc_GE_suscribir(s_ev_pulsar, PRIORIDAD_JUEGO, juego_tratar);
	
	// alama para pintar y contar tiempos
	s_ev_tick = svc_GE_reservar_ID();
	(void)svc_GE_suscribir(s_ev_tick, PRIORIDAD_JUEGO, juego_tratar);
	
	// alarma que dispara cada estado
	s_ev_timeout = svc_GE_reservar_ID();
	(void)svc_GE_suscribir(s_ev_timeout, PRIORIDAD_JUEGO, juego_tratar);
	
	// la tira de leds
	s_num_leds = drv_ledstrip_iniciar(0, ev_VOID);   // nunca mas de DRV_LEDSTRIP_MAX_LEDS
	drv_ledstrip_brillo(BRILLO);
	drv_ledstrip_paleta(COLOR_ROJO,     255,   0,   0);
	drv_ledstrip_paleta(COLOR_VERDE,      0, 255,   0);
	drv_ledstrip_paleta(COLOR_AZUL,       0,   0, 255);
	drv_ledstrip_paleta(COLOR_AMARILLO, 255, 180,   0);
	
	
	s_num_jugadores = (num_botones < MAX_JUGADORES) ? num_botones : MAX_JUGADORES;
	if(s_num_jugadores == 0u || s_num_leds == 0u) return;
	
	reiniciar_jugadores();
	svc_alarma_activar(svc_alarma_codificar(true, T_TICK_MS, 0), s_ev_tick, 0);
	entrar_e_inicio();
	
	rt_GE_lanzador(); // bucle
}

//primera prueba de leds en placa
/*void app_p5_ejecutar(void){
	uint8_t indices[5] = { 1, 2, 3, 4, COLOR_BLANCO };   // rojo, verde, azul, amarillo, blanco 

	(void)drv_ledstrip_iniciar(0, ev_VOID);
	drv_ledstrip_brillo(40);                             // bajito: no deslumbra ni gasta
	(void)drv_ledstrip_mostrar(indices);
}*/

