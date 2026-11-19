/* ************
 *
 * Test automatico del driver de secciones criticas. Solo se compila con
 * DRV_SC_TEST (config.h, MODO_TESTS). Devuelve 0 si todo es correcto o una mascara:
 *   bit0 (1)   entrar no cuenta la entrada
 *   bit1 (2)   las entradas anidadas no se cuentan bien
 *   bit2 (4)   una salida intermedia cierra la seccion critica
 *   bit3 (8)   la ultima salida no deja el contador a 0
 *   bit4 (16)  una salida sin entrada deja el contador por debajo de 0
 *   bit5 (32)  despues de una salida de mas, una nueva seccion no funciona
 */
#include "drv_sc.h"

#ifdef DRV_SC_TEST

uint32_t drv_sc_test(void){
	uint32_t errores = 0;
	uint32_t inicial = drv_sc_anidamiento();       /* deberia ser 0 */

	drv_sc_entrar();
	if (drv_sc_anidamiento() != inicial + 1u) errores |= 1;

	drv_sc_entrar();                                /* anidada */
	drv_sc_entrar();
	if (drv_sc_anidamiento() != inicial + 3u) errores |= 2;

	drv_sc_salir();
	drv_sc_salir();
	if (drv_sc_anidamiento() != inicial + 1u) errores |= 4;

	drv_sc_salir();
	if (drv_sc_anidamiento() != inicial) errores |= 8;

	if (inicial == 0u){
		drv_sc_salir();                             /* salida de mas */
		drv_sc_salir();
		if (drv_sc_anidamiento() != 0u) errores |= 16;

		drv_sc_entrar();
		if (drv_sc_anidamiento() != 1u) errores |= 32;
		drv_sc_salir();
		if (drv_sc_anidamiento() != 0u) errores |= 32;
	}
	return errores;
}

#else
/* Sin DRV_SC_TEST este fichero queda vacio: evita el aviso de unidad vacia */
typedef int drv_sc_test_vacio_t;
#endif
