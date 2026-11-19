/* *****************************************************************************
 * Versiones de parpadeo de las practicas 2, 3 y 4, movidas desde main.c.
 *   - blink_v1: retardo por bucle de instrucciones (busy-wait)
 *   - blink_v2: retardo por temporizador (espera activa hasta deadline)
 *   - blink_v3: activacion periodica por RSI y CPU en espera
 *   - blink_v4: runtime basico con cola de eventos
 *   - blink_v3_bis: runtime completo; tras 10 palpitaciones duerme y un
 *     boton lo despierta (el sistema se reinicia)
 *   - blink_wdt: prueba del watchdog; tras 5 palpitaciones provoca un
 *     overflow de la cola, se queda bloqueado y el watchdog lo reinicia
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
#include "rt_GE.h"
#include "svc_GE.h"
#include "svc_alarma.h"
#include "drv_botones.h"
#include "drv_WDT.h"

/* Constante de retardo en milisegundos */
#define RETARDO_MS        500u    /* medio segundo */
#define ev_T_PERIODICO_V4 1u      /* evento del blink 4 */
#define PALPITACIONES_ANTES_DE_DORMIR  10u   /* blink_v3_bis */
#define PRIORIDAD_PALPITAR             1u
#define PALPITACIONES_ANTES_DE_FALLAR  5u    /* blink_wdt */
#define LED_AVISO_WDT                  4u    /* blink_wdt: encendido si reinicio el watchdog */
#define EVENTOS_PARA_OVERFLOW          64u   /* mas que el tamanyo de la cola (32) */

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
 * BLINK v3 bis: parpadeo con el runtime completo (rt_GE, alarmas y botones).
 * Una alarma periodica cada RETARDO_MS conmuta el LED. Tras
 * PALPITACIONES_ANTES_DE_DORMIR palpitaciones (encendido + apagado) apaga
 * todos los LEDs y duerme. Un boton lo despierta y la ejecucion se reinicia.
 * Entre activaciones la CPU espera (lanzador de rt_GE).
 */
static LED_id_t s_led_bis = 1;
static EVENTO_T s_ev_palpitar = ev_VOID;
static uint32_t s_conmutaciones = 0;

/* Apaga todos los LEDs (drv_led_establecer devuelve 0 al pasarse del ultimo) */
static void apagar_leds(void){
	LED_id_t id = 1;
	while (drv_led_establecer(id, LED_OFF)) id++;
}

/* Tarea suscrita a la alarma periodica del blink */
static void palpitar(EVENTO_T ID_evento, uint32_t auxData){
	(void)ID_evento; (void)auxData;

	(void)drv_led_conmutar(s_led_bis);
	s_conmutaciones++;
	if (s_conmutaciones >= 2u * PALPITACIONES_ANTES_DE_DORMIR){
		svc_alarma_activar(0, s_ev_palpitar, 0);     /* cancelar el parpadeo */
		apagar_leds();
		drv_consumo_dormir();                       /* no retorna */
	}
}

static void blink_v3_bis(LED_id_t id){
	EVENTO_T ev_pulsar;

	s_led_bis = id;
	s_conmutaciones = 0;

	rt_GE_iniciar(apagar_leds);

	/* Botones: despiertan al sistema y cuentan como actividad del usuario */
	ev_pulsar = svc_GE_reservar_ID();
	(void)drv_botones_iniciar(rt_FIFO_encolar, ev_pulsar);
	(void)rt_GE_registrar_evento_usuario(ev_pulsar);

	s_ev_palpitar = svc_GE_reservar_ID();
	(void)svc_GE_suscribir(s_ev_palpitar, PRIORIDAD_PALPITAR, palpitar);

	(void)drv_led_establecer(id, LED_ON);
	svc_alarma_activar(svc_alarma_codificar(true, RETARDO_MS, 0), s_ev_palpitar, 0);

	rt_GE_lanzador();                               /* no retorna */
}

/* *****************************************************************************
 * BLINK WDT: prueba del watchdog. Al arrancar enciende LED_AVISO_WDT si el
 * reinicio anterior lo provoco el watchdog. Parpadea el LED con el runtime
 * (que alimenta el watchdog en el lanzador) y tras
 * PALPITACIONES_ANTES_DE_FALLAR palpitaciones llena la cola de eventos: el
 * overflow marca el canal de error y se queda en su while(1). Como ya no se
 * vuelve al lanzador, nadie alimenta el watchdog y a los rt_GE_TIMEOUT_WDT_S
 * segundos reinicia el sistema.
 */
/* Encola eventos sin tratarlos hasta desbordar la cola: no retorna */
static void provocar_bloqueo(void){
	uint32_t i;
	for (i = 0; i < EVENTOS_PARA_OVERFLOW; i++) rt_FIFO_encolar(s_ev_palpitar, i);
}

/* Tarea suscrita a la alarma periodica del blink */
static void palpitar_hasta_fallar(EVENTO_T ID_evento, uint32_t auxData){
	(void)ID_evento; (void)auxData;

	(void)drv_led_conmutar(s_led_bis);
	s_conmutaciones++;
	if (s_conmutaciones >= 2u * PALPITACIONES_ANTES_DE_FALLAR){
		svc_alarma_activar(0, s_ev_palpitar, 0);     /* cancelar el parpadeo */
		provocar_bloqueo();
	}
}

static void blink_wdt(LED_id_t id){
	s_led_bis = id;
	s_conmutaciones = 0;

	if (drv_WDT_hubo_reinicio()){
		(void)drv_led_establecer((LED_id_t)LED_AVISO_WDT, LED_ON);
	}

	rt_GE_iniciar(apagar_leds);

	s_ev_palpitar = svc_GE_reservar_ID();
	(void)svc_GE_suscribir(s_ev_palpitar, PRIORIDAD_PALPITAR, palpitar_hasta_fallar);

	(void)drv_led_establecer(id, LED_ON);
	svc_alarma_activar(svc_alarma_codificar(true, RETARDO_MS, 0), s_ev_palpitar, 0);

	rt_GE_lanzador();                               /* no retorna */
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
		case 5: blink_v3_bis((LED_id_t)3); break;   /* v3 bis, en el LED 3 */
		case 6: blink_wdt((LED_id_t)3); break;      /* prueba del watchdog, en el LED 3 */
		default: break;              /* version inexistente: no hace nada */
	}
}
