/* *****************************************************************************
 * HAL de secciones criticas para LPC2105
 *
 * Usa las funciones intrinsecas del compilador de Keil: __disable_irq()
 * deshabilita las IRQ y devuelve el valor que tenia antes la mascara de IRQ
 * (distinto de 0 si ya estaban deshabilitadas); __enable_irq() las habilita.
 * Al salir solo se habilitan si estaban habilitadas al entrar.
 */
#include "hal_sc.h"

uint32_t hal_sc_entrar(void){
	return (uint32_t)__disable_irq();
}

void hal_sc_salir(uint32_t estado){
	if (estado == 0u){
		__enable_irq();
	}
}
