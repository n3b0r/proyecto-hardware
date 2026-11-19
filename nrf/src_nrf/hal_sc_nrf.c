/* *****************************************************************************
 * HAL de secciones criticas para nRF52840
 *
 * Igual que en hal_tiempo_actual_tick64: se guarda PRIMASK, se deshabilitan
 * las IRQ y al salir se restaura PRIMASK tal y como estaba.
 */
#include "nrf.h"
#include "hal_sc.h"

uint32_t hal_sc_entrar(void){
	uint32_t primask = __get_PRIMASK();
	__disable_irq();
	return primask;
}

void hal_sc_salir(uint32_t estado){
	__set_PRIMASK(estado);
}
