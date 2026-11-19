/* *****************************************************************************
 * Driver del watchdog (drv_WDT), independiente del hardware
 *
 * Lo arranca el lanzador de rt_GE y lo alimenta en cada vuelta del bucle
 * principal. Si el programa se queda bloqueado (por ejemplo en el while(1) de
 * un overflow) deja de alimentarse y el watchdog reinicia el sistema.
 */
#ifndef DRV_WDT_H
#define DRV_WDT_H

#include <stdint.h>
#include <stdbool.h>

/** Arranca el watchdog con un tiempo maximo sin alimentar de sec segundos (0 = no arranca). */
void drv_WDT_iniciar(uint32_t sec);

/** Alimenta el watchdog para reiniciar la cuenta atras. Si no esta arrancado no hace nada. */
void drv_WDT_alimentar(void);

/** true si el ultimo reinicio lo provoco el watchdog (solo la primera vez que se pregunta). */
bool drv_WDT_hubo_reinicio(void);

#endif
