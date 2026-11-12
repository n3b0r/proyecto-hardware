/* *****************************************************************************
 * P.H.2025: main.c
 *
 * Programa principal de Proyecto Hardware.
 *
 * - Inicializa la plataforma: tiempo, GPIO, LEDs, diagnostico y consumo.
 * - Lanza el programa elegido con MODO_EJECUCION en config.h:
 *     MODO_TESTS  -> tests automaticos de los modulos (app_tests)
 *     MODO_JUEGO  -> Bit Counter-Strike (app_juego)
 *     MODO_P5     -> practica 5 (app_p5)
 *     MODO_BLINKS -> parpadeos de las practicas 2-4 (app_blinks, BLINK_VERSION)
 *
 * Cada aplicacion inicializa ademas los modulos que use (cola, gestor de
 * eventos, alarmas...).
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

#include "config.h"
#include "hal_gpio.h"
#include "drv_leds.h"
#include "drv_tiempo.h"
#include "svc_diagnostico.h"
#include "drv_consumo.h"

#include "app_tests.h"
#include "app_juego.h"
#include "app_p5.h"
#include "app_blinks.h"

/* *****************************************************************************
 * MAIN, Programa principal.
 */
int main(void){
	uint32_t Num_Leds;

	/* Init tiempo, es un reloj que indica el tiempo desde que comenzo la ejecucion */
	bool no_error = drv_tiempo_iniciar();

	hal_gpio_iniciar();	// llamamos a iniciar gpio antes de que lo hagan los drivers

	/* Configurar LEDs (IDs validos: 1..num_leds) */
	Num_Leds = drv_leds_iniciar();

	(void)svc_DIAGNOSTICO_iniciar();   /* inicia los monitores y reserva el canal 1 de error */
	drv_consumo_iniciar();             /* reserva su canal: a 1 con la CPU despierta */

	if (Num_Leds > 0 && no_error){
#if MODO_EJECUCION == MODO_TESTS
		(void)app_tests_ejecutar();
#elif MODO_EJECUCION == MODO_JUEGO
		app_juego_ejecutar();
#elif MODO_EJECUCION == MODO_P5
		app_p5_ejecutar();
#elif MODO_EJECUCION == MODO_BLINKS
		app_blinks_ejecutar(BLINK_VERSION);
#endif
	}

	/* En sistemas empotrados normalmente no se retorna */
	while (1) { /* idle */ }
	/* return 0; */
}
