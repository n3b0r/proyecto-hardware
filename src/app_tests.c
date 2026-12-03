/* *****************************************************************************
 * Ejecucion de los tests automaticos de todos los modulos.
 *
 * Cada resultado se guarda en su variable volatile para poder verlo en el
 * debugger (0 = correcto, si no la mascara de chequeos fallidos que documenta
 * el fichero xxx_test.c de cada modulo). En la placa se ve con los LEDs.
 *
 * Los tests reinician los modulos que prueban, asi que despues de
 * app_tests_ejecutar() no se debe seguir usando el sistema.
 */
#include "app_tests.h"
#include "config.h"
#include "drv_leds.h"
#include "svc_diagnostico.h"
#include "rt_fifo.h"
#include "svc_GE.h"
#include "svc_alarma.h"
#include "rt_GE.h"
#include "drv_botones.h"
#include "drv_sc.h"
#include "drv_ledstrip.h"
#include "rt_estadisticas.h"

#define LED_TESTS_OK     1
#define LED_TESTS_FALLO  2

#if MODO_EJECUCION == MODO_TESTS

static volatile uint32_t s_errores_diagnostico = 0xFFFFFFFFu;
static volatile uint32_t s_errores_fifo        = 0xFFFFFFFFu;
static volatile uint32_t s_errores_GE          = 0xFFFFFFFFu;
static volatile uint32_t s_errores_alarma      = 0xFFFFFFFFu;
static volatile uint32_t s_errores_rt_GE        = 0xFFFFFFFFu;
static volatile uint32_t s_errores_botones      = 0xFFFFFFFFu;
static volatile uint32_t s_errores_sc           = 0xFFFFFFFFu;
static volatile uint32_t s_errores_ledstrip	= 0xFFFFFFFFu;
static volatile uint32_t s_errores_estadisticas = 0xFFFFFFFFu;

uint32_t app_tests_ejecutar(void){
	uint32_t errores_totales;

	s_errores_diagnostico = svc_DIAGNOSTICO_test();
	s_errores_fifo        = rt_FIFO_test();
	s_errores_GE          = svc_GE_test();
	s_errores_alarma      = svc_alarma_test();
	s_errores_rt_GE       = rt_GE_test();
	s_errores_botones     = drv_botones_test();
	s_errores_sc          = drv_sc_test();
	s_errores_ledstrip						= drv_ledstrip_test();
	s_errores_estadisticas = rt_estadisticas_test();

	errores_totales = s_errores_diagnostico | s_errores_fifo | s_errores_GE | s_errores_alarma |
	                  s_errores_rt_GE | s_errores_botones | s_errores_sc | s_errores_ledstrip |
	                  s_errores_estadisticas;

	if (errores_totales == 0){
		(void)drv_led_establecer(LED_TESTS_OK, LED_ON);
	} else {
		(void)drv_led_establecer(LED_TESTS_FALLO, LED_ON);
	}
	return errores_totales;
}

#else
/* Fuera de MODO_TESTS no hay tests compilados */
uint32_t app_tests_ejecutar(void){
	return 0;
}
#endif
