/* *****************************************************************************
 * Driver de secciones criticas (drv_sc)
 *
 * El contador y el estado guardado solo se tocan con las IRQ ya
 * deshabilitadas (despues de hal_sc_entrar y antes de hal_sc_salir), asi que
 * una RSI no puede modificarlos a medias. Si una RSI abre una seccion critica
 * es porque el programa no tenia ninguna abierta (si no, la RSI no habria
 * entrado): la RSI guarda su propio estado y lo restaura al salir.
 */
#include "drv_sc.h"
#include "hal_sc.h"

static uint32_t s_anidamiento = 0;        /* secciones criticas abiertas */
static uint32_t s_estado_irq  = 0;        /* IRQ antes de la primera entrada */

void drv_sc_entrar(void){
	uint32_t estado = hal_sc_entrar();      /* desde aqui, IRQ deshabilitadas */

	if (s_anidamiento == 0){
		s_estado_irq = estado;               /* primera entrada: guardar como estaban */
	}
	s_anidamiento++;
}

void drv_sc_salir(void){
	if (s_anidamiento == 0){
		return;                              /* salida sin entrada: no bajar de 0 */
	}
	s_anidamiento--;
	if (s_anidamiento == 0){
		hal_sc_salir(s_estado_irq);          /* ultima salida: dejarlas como estaban */
	}
}

uint32_t drv_sc_anidamiento(void){
	return s_anidamiento;
}
