/* *****************************************************************************
 * Practica 5
 * Pendiente de implementar.
 */
#include "app_p5.h"

#include "drv_ledstrip.h"

void app_p5_ejecutar(void){
	uint8_t indices[5] = { 1, 2, 3, 4, COLOR_BLANCO };   /* rojo, verde, azul, amarillo, blanco */

	(void)drv_ledstrip_iniciar(0, ev_VOID);
	drv_ledstrip_brillo(40);                             /* bajito: no deslumbra ni gasta */
	(void)drv_ledstrip_mostrar(indices);
}	/* pendiente */

