/* *****************************************************************************
 * Bit Counter-Strike (practica 4)
 *
 * Se enciende un LED y el jugador tiene un tiempo para pulsar su boton (el
 * LED i va con el boton i). Cada acierto reduce ese tiempo; un fallo (boton
 * equivocado o fuera de tiempo) enciende todos los LEDs un momento y vuelve a
 * la dificultad inicial. Mismo codigo en LPC2105 y nRF52840: se juega con
 * tantos pares LED-boton como tenga la placa (board.h).
 * Con 20 s sin pulsar ningun boton el sistema duerme; un boton lo despierta y
 * empieza una partida nueva.
 */
#ifndef APP_JUEGO_H
#define APP_JUEGO_H

/** Inicializa el runtime, los botones y el juego, y lo lanza. No retorna. */
void app_juego_ejecutar(void);

#endif
