/* *****************************************************************************
 * Configuracion de compilacion del proyecto (comun a LPC2105 y nRF52840).
 *
 * MODO_EJECUCION elige que programa se compila y lanza desde main:
 *   MODO_TESTS  -> pasa los tests automaticos de todos los modulos
 *   MODO_JUEGO  -> Bit Counter-Strike (practica 4)
 *   MODO_P5     -> practica 5
 *   MODO_BLINKS -> las versiones de parpadeo de las practicas 2, 3 y 4
 *
 * En MODO_TESTS se activan aqui los XXX_TEST de cada modulo, que habilitan
 * sus funciones de test y su comportamiento de prueba (p.e. rt_FIFO no se
 * bloquea en overflow). En el resto de modos no se compila nada de test.
 */
#ifndef CONFIG_H
#define CONFIG_H

#define MODO_TESTS   1
#define MODO_JUEGO   2
#define MODO_P5      3
#define MODO_BLINKS  4


#ifndef MODO_EJECUCION                 // un target de Keil lo puede fijar (C/C++ > Define)
	#define MODO_EJECUCION  MODO_P5    // <- modo a compilar
#endif

#define BLINK_VERSION   5              // version de blink en MODO_BLINKS (1..4, 5 = blink_v3_bis, 6 = prueba WDT)

#if MODO_EJECUCION == MODO_TESTS
	#define SVC_DIAGNOSTICO_TEST
	#define RT_FIFO_TEST
	#define SVC_GE_TEST
	#define SVC_ALARMA_TEST
	#define RT_GE_TEST
	#define DRV_BOTONES_TEST
	#define DRV_SC_TEST
	#define DRV_LEDSTRIP_TEST
	#define RT_ESTADISTICAS_TEST
#endif

// Estadisticas de depuracion (RF5, rt_estadisticas): en todo salvo en el target
// Release, que define RELEASE (Options for Target > C/C++ > Define). En
// MODO_TESTS siempre, para poder probarlas.
#if !defined(RELEASE) || MODO_EJECUCION == MODO_TESTS
	#define RT_ESTADISTICAS
#endif

#if (MODO_EJECUCION < MODO_TESTS) || (MODO_EJECUCION > MODO_BLINKS)
	#error "MODO_EJECUCION no valido"
#endif

#endif
