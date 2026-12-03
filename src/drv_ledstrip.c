#include "drv_ledstrip.h"
#include "board.h"

#if !defined(LEDSTRIP_NUM_LEDS) || !defined(LEDSTRIP_PIN)
	#error "Falta LEDSTRIP_NUM_LEDS o LEDSTRIP_PIN en el board_xxx.h de la placa"
#endif
#if LEDSTRIP_NUM_LEDS > DRV_LEDSTRIP_MAX_LEDS
	#error "LEDSTRIP_NUM_LEDS mayor que DRV_LEDSTRIP_MAX_LEDS"
#endif

#ifdef DRV_LEDSTRIP_TEST
	/* En el test el HAL se sustituye por una simulacion (drv_ledstrip_test.c) */
	#include "hal_ws2812.h"
	void test_ws2812_iniciar(HAL_GPIO_PIN_T pin, hal_ws2812_cb_t cb_fin);
	void test_ws2812_enviar(const uint8_t *grb, uint32_t num_bytes);
	#define WS_INICIAR  test_ws2812_iniciar
	#define WS_ENVIAR   test_ws2812_enviar
#else
	#include "hal_ws2812.h"
	#define WS_INICIAR  hal_ws2812_iniciar
	#define WS_ENVIAR   hal_ws2812_enviar
#endif

static uint8_t           s_paleta[256][3];                  /* R, G, B */
static uint8_t           s_fb[LEDSTRIP_NUM_LEDS * 3u];      /* G, R, B por LED */
static uint8_t           s_brillo = 255u;
static volatile bool     s_ocupado = false;
static drv_ledstrip_cb_t s_cb = 0;
static EVENTO_T          s_ev_fin = ev_VOID;

/* Callback del HAL al terminar el envio (con DMA, en modo IRQ) */
static void fin_envio(void){
	s_ocupado = false;
	if (s_cb != 0 && s_ev_fin != ev_VOID) s_cb(s_ev_fin, 0);
}

static void poner_color(uint8_t i, uint8_t r, uint8_t g, uint8_t b){
	s_paleta[i][0] = r;
	s_paleta[i][1] = g;
	s_paleta[i][2] = b;
}

static uint8_t escalar(uint8_t c){
	return (uint8_t)(((uint32_t)c * ((uint32_t)s_brillo + 1u)) >> 8);
}

uint32_t drv_ledstrip_iniciar(drv_ledstrip_cb_t cb, EVENTO_T ev_fin){
	uint32_t i;

	s_cb      = cb;
	s_ev_fin  = ev_fin;
	s_brillo  = 255u;
	s_ocupado = false;

	for (i = 0; i < 256u; i++) poner_color((uint8_t)i, 0, 0, 0);
	poner_color(COLOR_BLANCO, 255, 255, 255);

	WS_INICIAR(LEDSTRIP_PIN, fin_envio);

	drv_ledstrip_apagar();
	return LEDSTRIP_NUM_LEDS;
}

void drv_ledstrip_paleta(uint8_t indice, uint8_t r, uint8_t g, uint8_t b){
	if (indice == COLOR_NEGRO || indice == COLOR_BLANCO) return;
	poner_color(indice, r, g, b);
}

void drv_ledstrip_brillo(uint8_t brillo){
	s_brillo = brillo;
}

bool drv_ledstrip_mostrar(const uint8_t *indices){
	uint32_t i;

	if (indices == 0 || s_ocupado) return false;

	for (i = 0; i < LEDSTRIP_NUM_LEDS; i++){
		const uint8_t *rgb = s_paleta[indices[i]];
		s_fb[3u * i]      = escalar(rgb[1]);     /* G */
		s_fb[3u * i + 1u] = escalar(rgb[0]);     /* R */
		s_fb[3u * i + 2u] = escalar(rgb[2]);     /* B */
	}

	s_ocupado = true;                 /* antes de enviar: con GPIO fin_envio llega ya */
	WS_ENVIAR(s_fb, LEDSTRIP_NUM_LEDS * 3u);
	return true;
}

void drv_ledstrip_apagar(void){
	uint8_t  apagada[LEDSTRIP_NUM_LEDS];
	uint32_t i;

	for (i = 0; i < LEDSTRIP_NUM_LEDS; i++) apagada[i] = COLOR_NEGRO;
	while (!drv_ledstrip_mostrar(apagada)) { }    /* espera al envio en curso */
	while (s_ocupado) { }                         /* y a que este salga entero */
}
