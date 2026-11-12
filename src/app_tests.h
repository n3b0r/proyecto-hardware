/* *****************************************************************************
 * Ejecucion de los tests automaticos de todos los modulos (MODO_TESTS).
 */
#ifndef APP_TESTS_H
#define APP_TESTS_H

#include <stdint.h>

// Pasa todos los tests. Devuelve 0 si todos son correctos.
// Enciende el LED 1 si todo es correcto y el LED 2 si algun test falla.
uint32_t app_tests_ejecutar(void);

#endif
