/* *****************************************************************************
 * Versiones de parpadeo de las practicas 2, 3 y 4 (demostradores).
 */
#ifndef APP_BLINKS_H
#define APP_BLINKS_H

#include <stdint.h>

// Lanza la version de blink indicada (1..4). No retorna si la version es valida.
// Si la version no existe, retorna y main se queda en su bucle final.
void app_blinks_ejecutar(uint32_t version);

#endif
