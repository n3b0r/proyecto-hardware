/* *****************************************************************************
 * Versiones de parpadeo de las practicas 2, 3 y 4, movidas desde main.c.
 *   - blink_v1: retardo por bucle de instrucciones (busy-wait)
 *   - blink_v2: retardo por temporizador (espera activa hasta deadline)
 *   - blink_v3: activacion periodica por RSI y CPU en espera
 *   - blink_v4: runtime basico con cola de eventos
 * Se compilan todas y se elige en ejecucion con app_blinks_ejecutar().
 */
#include <stdint.h>
#include <stdbool.h>

#include "app_blinks.h"
#include "drv_leds.h"
#include "drv_tiempo.h"
#include "drv_consumo.h"
#include "rt_evento_t.h"
#include "rt_fifo.h"

/* Constante de retardo en milisegundos */
#define RETARDO_MS        500u    /* medio segundo */
#define ev_T_PERIODICO_V4 1u      /* evento del blink 4 */

/* *****************************************************************************
 * BLINK v1: parpadeo de un LED conmutando on/off.
 * Retardo por bucle de instrucciones (busy-wait). Solo usa el driver de LEDs.
 */
static void blink_v1(LED_id_t id) {

	drv_led_establecer(id, LED_ON);
    while (1) {
        volatile uint32_t tmo = 20000000u;  /* ajustad para vuestro reloj */
        while (tmo--) { /* nop */ }
        (void)drv_led_conmutar(id);
    }
}

/* *****************************************************************************
 * BLINK v2, parpadeo de un led conmutando on/off
 * activacion por tiempo, usa tanto manejador del led como el del tiempo
 */
static void blink_v2(LED_id_t id) {
    Tiempo_ms_t siguiente_activacion;

    /* Encender LED inicial */
    drv_led_establecer(id, LED_ON);

    /* Tomar tiempo de referencia */
    siguiente_activacion = drv_tiempo_actual_ms();

    /* Bucle principal: conmutar con temporizador */
    while (true) {
        siguiente_activacion += RETARDO_MS;     /* calcular la siguiente activacion */
        drv_tiempo_esperar_hasta_ms(siguiente_activacion);
        (void)drv_led_conmutar(id);
    }
}

/* *****************************************************************************
 * BLINK v3: callback del temporizador periodico. Se ejecuta en modo RSI:
 * solo conmuta el led
 */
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

/* *****************************************************************************
 * BLINK v4, parpadeo con runtime basico (orientado a eventos).
 */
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

/* *****************************************************************************
 * Lanza la version pedida. Cada blink usa un LED distinto (el de su numero).
 */
void app_blinks_ejecutar(uint32_t version){
	switch (version){
		case 1: blink_v1((LED_id_t)1); break;
		case 2: blink_v2((LED_id_t)2); break;
		case 3: blink_v3((LED_id_t)3); break;
		case 4: blink_v4((LED_id_t)4); break;
		default: break;              /* version inexistente: no hace nada */
	}
}
