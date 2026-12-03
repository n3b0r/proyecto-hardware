/* ************
 *
 * Test automatico de las estadisticas. Solo se compila con RT_ESTADISTICAS_TEST
 * (config.h, MODO_TESTS). Simula dos eventos que llevan 1 ms y 3 ms en la cola
 * (con 1 y 4 eventos pendientes) y una espera. Devuelve 0 si todo es correcto
 * o una mascara:
 *   bit0 (1)   veces no vale 2
 *   bit1 (2)   cola_max_us no es ~3 ms (el mayor de los dos)
 *   bit2 (4)   cola_total_us no es ~4 ms (1 + 3)
 *   bit3 (8)   pendientes_max no vale 4
 *   bit4 (16)  la espera no cuadra (espera_us mayor que total_us)
 */
#include "rt_estadisticas.h"

#ifdef RT_ESTADISTICAS_TEST

#define ID_PRUEBA  1u
#define MARGEN_US  500u      /* lo que tarda el propio test en llamar a las funciones */

uint32_t rt_estadisticas_test(void){
	static const RT_ESTADISTICAS_T vacias = { 0 };
	RT_ESTADISTICAS_EVENTO_T *e = &rt_estadisticas.ev[ID_PRUEBA];
	uint32_t    errores = 0;
	Tiempo_us_t ahora;

	rt_estadisticas = vacias;

	ahora = drv_tiempo_actual_us();
	rt_estadisticas_evento(ID_PRUEBA, ahora - 1000u, 1);   /* encolado hace 1 ms */
	rt_estadisticas_evento(ID_PRUEBA, ahora - 3000u, 4);   /* encolado hace 3 ms */

	if (e->veces != 2u) errores |= 1;
	if (e->cola_max_us < 3000u || e->cola_max_us > 3000u + MARGEN_US) errores |= 2;
	if (e->cola_total_us < 4000u || e->cola_total_us > 4000u + 2u * MARGEN_US) errores |= 4;
	if (rt_estadisticas.pendientes_max != 4u) errores |= 8;

	rt_estadisticas_espera_inicio();
	rt_estadisticas_espera_fin();
	if (rt_estadisticas.espera_us > rt_estadisticas.total_us) errores |= 16;

	rt_estadisticas = vacias;          /* dejarlas limpias */
	return errores;
}

#else
/* Sin RT_ESTADISTICAS_TEST este fichero queda vacio: evita el aviso de unidad vacia */
typedef int rt_estadisticas_test_vacio_t;
#endif
