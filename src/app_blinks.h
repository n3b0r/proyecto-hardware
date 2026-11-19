/* *****************************************************************************
 * Versiones de parpadeo de las practicas 2, 3 y 4 (demostradores).
 */
#ifndef APP_BLINKS_H
#define APP_BLINKS_H

#include <stdint.h>

/**
 * Lanza la version de parpadeo indicada: 1..4 (cada una en el LED de su numero)
 * o 5 = blink_v3_bis (LED 3) o 6 = prueba del watchdog (LED 3, y LED 4 tras un reinicio del watchdog).
 * No retorna si la version es valida. Si no existe, retorna sin hacer nada.
 */
void app_blinks_ejecutar(uint32_t version);

#endif
