/* ************
 *
 * Test automatico de la cola de eventos. Solo se compila con RT_FIFO_TEST
 * definido en rt_fifo.h. Devuelve 0 si todo es correcto o una mascara:
 *   bit0 (1)   extraer no devuelve 1 con un evento pendiente
 *   bit1 (2)   evento extraido distinto del encolado (orden/datos)
 *   bit2 (4)   extraer devuelve algo con la cola vacia
 *   bit3 (8)   estadisticas incorrectas
 *   bit4 (16)  overflow detectado antes de llenar la cola
 *   bit5 (32)  overflow NO detectado al encolar el evento 33
 *   bit6 (64)  la cola perdio/altero eventos al desbordar
 *   bit7 (128) fallo al reutilizar la cola tras extraer
 *   bit8 (256) inicializar no borra la marca de overflow
 */
#include "rt_fifo.h"

#ifdef RT_FIFO_TEST

/* IDs de prueba: el test no depende de los eventos que reserven otros modulos */
#define EV_PRUEBA_1  1u
#define EV_PRUEBA_2  2u

uint32_t rt_FIFO_test(void){
	EVENTO_T id;
	uint32_t aux;
	Tiempo_us_t ts;
	uint32_t i;
	uint32_t errores = 0;

	rt_FIFO_inicializar();

	/* Test 1: modo circular, 100 eventos (mas de 3 vueltas a la cola de 32) */
	for (i = 0; i < 100; i++){
		rt_FIFO_encolar(EV_PRUEBA_1, i);
		if (rt_FIFO_extraer(&id, &aux, &ts) != 1) errores |= 1;
		if (id != EV_PRUEBA_1 || aux != i)     errores |= 2;
	}
	if (rt_FIFO_extraer(&id, &aux, &ts) != 0) errores |= 4;
	if (rt_FIFO_estadisticas(EV_PRUEBA_1) != 100 ||
	    rt_FIFO_estadisticas(ev_VOID) != 100) errores |= 8;

	/* Test 2: llenar exactamente 32 sin extraer: no debe haber overflow */
	for (i = 0; i < 32; i++) rt_FIFO_encolar(EV_PRUEBA_2, 1000 + i);
	if (rt_FIFO_hubo_overflow()) errores |= 16;

	/* El evento 33 debe provocar overflow */
	rt_FIFO_encolar(EV_PRUEBA_2, 9999);
	if (!rt_FIFO_hubo_overflow()) errores |= 32;

	/* Los 32 pendientes deben seguir intactos (el 9999 no se encolo) */
	if (rt_FIFO_extraer(&id, &aux, &ts) != 32 || aux != 1000) errores |= 64;

	/* Test 3: tras liberar un hueco se puede encolar de nuevo */
	rt_FIFO_encolar(EV_PRUEBA_2, 2000);
	for (i = 1; i < 32; i++){
		if (rt_FIFO_extraer(&id, &aux, &ts) == 0 || aux != 1000 + i) errores |= 64;
	}
	if (rt_FIFO_extraer(&id, &aux, &ts) != 1 || aux != 2000) errores |= 128;
	if (rt_FIFO_extraer(&id, &aux, &ts) != 0)                errores |= 4;

	/* Test 4: inicializar deja la cola vacia y sin overflow */
	rt_FIFO_inicializar();
	if (rt_FIFO_hubo_overflow() || rt_FIFO_extraer(&id, &aux, &ts) != 0) errores |= 256;

	return errores;
}

#else
/* Sin RT_FIFO_TEST este fichero queda vacio: evita el aviso de unidad vacia */
typedef int rt_fifo_test_vacio_t;
#endif
