/* *****************************************************************************
 * P.H.2025: main.c
 *
 * Programa principal de la práctica 2 de Proyecto Hardware.
 *
 * - Inicializa la HAL de GPIO y el driver de LEDs.
 * - Invoca a las funciones de parpadeo (blink_v1 o blink_v2) según la sesión.
 *
 * Versión de prácticas:
 *   - Sesión 1: blink_v1 -> parpadeo con retardo por bucle de instrucciones.
 *   - Sesión 2: blink_v2 -> parpadeo controlado por temporizador.
 *
 * Notas:
 *   - El identificador de LED comienza en 1 (primer LED definido en board.h).
 *   - El bucle principal no retorna (sistema embebido).
 *
 * Autores: Enrique Torrs
 * Universidad de Zaragoza
 * ****************************************************************************/

#include <stdint.h>
#include <stdbool.h>

#include "hal_gpio.h"
#include "drv_leds.h"
#include "drv_tiempo.h"
#include "svc_diagnostico.h"
#include "drv_consumo.h"
#include "rt_evento_t.h"
#include "rt_fifo.h"

/* Constante de retardo en milisegundos */
#define RETARDO_MS 500u 		 /* ejemplo: medio segundo */
#define ev_T_PERIODICO_V4 1u // evento del blink 4
#define BLINK_VERSION 4  //Versión de parpadeo a compilar


// Si = 1 -> blink_v1: retardo por bucle de instrucciones
// Si = 2 -> blink_v2: retardo por temporizador 

/* Prototipos custom para evitar warning al compilar */
#if BLINK_VERSION == 1
static void blink_v1(LED_id_t id);
#elif BLINK_VERSION == 2
static void blink_v2(LED_id_t id);
#elif BLINK_VERSION == 3
static void blink_v3(LED_id_t id);
static void leds_c(uint32_t id, uint32_t ms);
#elif BLINK_VERSION == 4
static void blink_v4(LED_id_t id);
#endif

/* Conservamos prototipos originales para tener contexto de donde viene el código condicional anterior */
//static void blink_v1(LED_id_t id);
//static void blink_v2(LED_id_t id);


#if BLINK_VERSION == 1
/* *****************************************************************************
 * BLINK v1: parpadeo de un LED conmutando on/off.
 * Retardo por bucle de instrucciones (busy-wait). Solo usa el driver de LEDs.
 * para realizar la primera sesión de la practica
 */
static void blink_v1(LED_id_t id) {

	drv_led_establecer(id, LED_ON);
    while (1) {
        volatile uint32_t tmo = 20000000u;  /* ajustad para vuestro reloj */
        while (tmo--) { /* nop */ }
        (void)drv_led_conmutar(id);
    }
}
#endif


#if BLINK_VERSION == 2
/* *****************************************************************************
 * BLINK v2, parpadeo de un led conmutando on/off 
 * activacion por tiempo, usa tanto manejador del led como el del tiempo
 * para realizar en la segunda sesion de la practica, version a entregar
 */
static void blink_v2(LED_id_t id) {
    Tiempo_ms_t siguiente_activacion;	

    /* Encender LED inicial */
    drv_led_establecer(id, LED_ON);

    /* Tomar tiempo de referencia */
    siguiente_activacion = drv_tiempo_actual_ms();
	
    /* Bucle principal: conmutar con temporizador */
    while (true) {
        siguiente_activacion += RETARDO_MS;     /* calcular la siguiente activación */
        drv_tiempo_esperar_hasta_ms(siguiente_activacion);
        (void)drv_led_conmutar(id);

        /* Aquí podrían añadirse otras tareas periódicas */
    }
}
#endif

#if BLINK_VERSION == 3
/* Callback del temporizador periodico. Se ejecuta en modo RSI: solo conmuta el led */
static volatile uint32_t s_despertar = 0;
static void leds_c(uint32_t id, uint32_t ms){
	(void)ms;
	(void)drv_led_conmutar((LED_id_t)id);
}

static void blink_v3(LED_id_t id){
	drv_led_establecer(id, LED_ON);
	drv_tiempo_periodico_ms(RETARDO_MS, leds_c, id);   /* RSI cada 500 ms */
	while (1){
		drv_consumo_esperar();                          /* __WFI: la CPU duerme */
		s_despertar++;
	}
}
#endif

#if BLINK_VERSION == 4
/* *****************************************************************************
 * BLINK v4, parpadeo con runtime basico (orientado a eventos).
*/
#ifdef RT_FIFO_TEST
static volatile uint32_t s_errores_test_cola = 0xFFFFFFFFu;
 
static void blink_v4(LED_id_t id) {
    s_errores_test_cola = rt_FIFO_test();
    if (s_errores_test_cola == 0) {
        drv_led_establecer(id, LED_ON);
    }
    while (1) { /* fin del test: ver s_errores_test_cola */ }
}
#else
static void blink_v4(LED_id_t id) {
    EVENTO_T    ev_id;
    uint32_t    ev_aux;
    Tiempo_us_t ev_ts;
 
    rt_FIFO_inicializar();
 
    drv_led_establecer(id, LED_ON);
    /* El callback del driver tiene la forma (id_evento, ms), igual que rt_FIFO_encolar */
    drv_tiempo_periodico_ms(RETARDO_MS, rt_FIFO_encolar, ev_T_PERIODICO_V4);
 
    while (1) {
        if (rt_FIFO_extraer(&ev_id, &ev_aux, &ev_ts)) {
            /* Planificador: trata el evento extraido */
            if (ev_id == ev_T_PERIODICO_V4) {
                (void)drv_led_conmutar(id);
            }
        } else {
            drv_consumo_esperar();   /* nada pendiente: la CPU espera */
        }
    }
}
#endif
#endif

/* *****************************************************************************
 * MAIN, Programa principal.
 * para la primera sesion se debe usar la funcion de blink_v1 sin temporizadores
 * para la entrega final se debe incocar blink_v2
 */
#ifdef SVC_DIAGNOSTICO_TEST
static volatile uint32_t s_errores_test_diagnostico = 0xFFFFFFFFu;
#endif

int main(void){
	uint32_t Num_Leds;

  /* Init tiempo, es un reloj que indica el tiempo desde que comenzo la ejecución */
  bool no_error = drv_tiempo_iniciar(); // para la sesion 2 de practica 2. Se cambia nombre de error a "no_error" ya que el nombre de la variable es confuso.
	
	hal_gpio_iniciar();	// llamamos a iniciar gpio antesde que lo hagan los drivers
	
	/* Configurar LEDs (IDs válidos: 1..num_leds) */
	Num_Leds = drv_leds_iniciar();
	
	(void)svc_DIAGNOSTICO_iniciar();   /* inicia los monitores y reserva el canal 1 de error */
	drv_consumo_iniciar();             /* reserva su canal: a 1 con la CPU despierta */

#ifdef SVC_DIAGNOSTICO_TEST
	s_errores_test_diagnostico = svc_DIAGNOSTICO_test();   /* 0 = OK */
	(void)Num_Leds; (void)no_error;
#else
	if (Num_Leds > 0 && no_error){
	#if BLINK_VERSION == 1
			blink_v1((LED_id_t)1);
	#elif BLINK_VERSION == 2
			blink_v2((LED_id_t)2);
	#elif BLINK_VERSION == 3
			blink_v3((LED_id_t)3);
	#else
			blink_v4((LED_id_t)4);
	#endif
	}
#endif

    /* En sistemas empotrados normalmente no se retorna */
    while (1) { /* idle */ }
    /* return 0; */
}
