/* *****************************************************************************
 * HAL del watchdog (hal_WDT)
 *
 * Una vez arrancado hay que alimentarlo antes de que pase el tiempo maximo;
 * si no, reinicia el sistema. Una vez arrancado no se puede parar.
 */
#ifndef HAL_WDT_H
#define HAL_WDT_H

#include <stdint.h>
#include <stdbool.h>

/** Configura el tiempo maximo sin alimentar (en segundos) y arranca el watchdog. */
void hal_WDT_iniciar(uint32_t sec);

/** Alimenta el watchdog: vuelve a empezar la cuenta. Llamar sin poder ser
 *  interrumpido (en el LPC las dos escrituras deben ir seguidas). */
void hal_WDT_feed(void);

/** true si el ultimo reinicio lo provoco el watchdog. Borra la marca. */
bool hal_WDT_reinicio_por_WDT(void);

#endif
