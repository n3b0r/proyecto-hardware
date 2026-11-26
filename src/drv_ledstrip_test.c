/* ************
 *
 * Test automatico del driver de la tira de LEDs. Solo se compila con
 * DRV_LEDSTRIP_TEST (config.h, MODO_TESTS). El HAL se sustituye por uno falso
 * que guarda el framebuffer recibido y avisa del fin cuando se le dice.
 * Devuelve 0 si todo es correcto o una mascara:
 *   bit0 (1)   iniciar no devuelve el numero de LEDs o no apaga la tira
 *   bit1 (2)   los colores no salen en orden G, R, B
 *   bit2 (4)   el brillo no escala o se pierde la paleta
 *   bit3 (8)   se puede cambiar el negro o el blanco
 *   bit4 (16)  mostrar no se rechaza mientras hay un envio en curso
 */
#include "drv_ledstrip.h"
#include "board.h"

#ifdef DRV_LEDSTRIP_TEST
#include "hal_ws2812.h"

/* ---- HAL falso ---------------------------------------------------------- */
static hal_ws2812_cb_t s_cb_fin = 0;
static const uint8_t  *s_fb = 0;        /* ultimo framebuffer recibido */
static bool            s_fin_auto = true;

void test_ws2812_iniciar(HAL_GPIO_PIN_T pin, hal_ws2812_cb_t cb_fin){
	(void)pin;
	s_cb_fin = cb_fin;
}

void test_ws2812_enviar(const uint8_t *grb, uint32_t num_bytes){
	(void)num_bytes;
	s_fb = grb;
	if (s_fin_auto) s_cb_fin();          /* como el GPIO: termina al momento */
}

/* Pinta todos los LEDs con el indice y mira si el primero sale con esos G, R, B */
static bool pintar_y_ver(uint8_t indice, uint8_t g, uint8_t r, uint8_t b){
	uint8_t  indices[LEDSTRIP_NUM_LEDS];
	uint32_t i;
	for (i = 0; i < LEDSTRIP_NUM_LEDS; i++) indices[i] = indice;
	(void)drv_ledstrip_mostrar(indices);
	return s_fb[0] == g && s_fb[1] == r && s_fb[2] == b;
}

uint32_t drv_ledstrip_test(void){
	uint8_t  indices[LEDSTRIP_NUM_LEDS] = { 0 };
	uint32_t errores = 0;

	s_fin_auto = true;

	/* Iniciar: numero de LEDs y tira apagada */
	if (drv_ledstrip_iniciar(0, ev_VOID) != LEDSTRIP_NUM_LEDS) errores |= 1;
	if (s_fb == 0 || s_fb[0] != 0 || s_fb[1] != 0 || s_fb[2] != 0) errores |= 1;

	/* Orden GRB: R=10 G=20 B=30 -> 20, 10, 30 */
	drv_ledstrip_paleta(7, 10, 20, 30);
	if (!pintar_y_ver(7, 20, 10, 30)) errores |= 2;

	/* Brillo a la mitad y vuelta al maximo */
	drv_ledstrip_brillo(128);
	if (!pintar_y_ver(7, 10, 5, 15)) errores |= 4;
	drv_ledstrip_brillo(255);
	if (!pintar_y_ver(7, 20, 10, 30)) errores |= 4;

	/* Negro y blanco fijos */
	drv_ledstrip_paleta(COLOR_NEGRO, 1, 2, 3);
	drv_ledstrip_paleta(COLOR_BLANCO, 1, 2, 3);
	if (!pintar_y_ver(COLOR_NEGRO, 0, 0, 0))        errores |= 8;
	if (!pintar_y_ver(COLOR_BLANCO, 255, 255, 255)) errores |= 8;

	/* Envio en curso (como el DMA): se rechaza hasta que llega el fin */
	s_fin_auto = false;
	if (!drv_ledstrip_mostrar(indices)) errores |= 16;
	if ( drv_ledstrip_mostrar(indices)) errores |= 16;   /* ocupado */
	s_cb_fin();                                          /* "RSI" de fin */
	if (!drv_ledstrip_mostrar(indices)) errores |= 16;
	s_cb_fin();

	s_fin_auto = true;
	return errores;
}

#else
/* Sin DRV_LEDSTRIP_TEST este fichero queda vacio: evita el aviso de unidad vacia */
typedef int drv_ledstrip_test_vacio_t;
#endif
