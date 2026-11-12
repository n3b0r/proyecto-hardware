/* *****************************************************************************
 * Ejecucion de los tests automaticos de todos los modulos (MODO_TESTS).
 */
#ifndef APP_TESTS_H
#define APP_TESTS_H

#include <stdint.h>

/**
 * Pasa los tests de todos los modulos (solo en MODO_TESTS; en otro modo
 * devuelve 0 sin hacer nada). Devuelve 0 si todos son correctos.
 * Enciende el LED 1 si todo es correcto y el LED 2 si algun test falla.
 * Los tests reinician los modulos que prueban: despues no se sigue usando el sistema.
 */
uint32_t app_tests_ejecutar(void);

#endif
