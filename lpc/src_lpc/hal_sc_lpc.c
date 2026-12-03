/* *****************************************************************************
 * HAL de secciones criticas para LPC2105
 *
 * El programa se ejecuta en modo usuario, y en ese modo no se puede cambiar el
 * bit I del CPSR: __disable_irq() no tiene efecto. Por eso las interrupciones
 * se deshabilitan en el controlador (VIC), cuyos registros si se pueden
 * escribir desde modo usuario:
 *   - entrar: se guarda que fuentes estaban habilitadas (VICIntEnable) y se
 *     deshabilitan todas (VICIntEnClr).
 *   - salir: se vuelven a habilitar exactamente las que estaban (VICIntEnable
 *     solo pone a 1 los bits que se escriben a 1). Si al entrar ya estaban
 *     todas deshabilitadas (seccion critica anidada), al salir siguen igual.
 * Una interrupcion que llegue durante la seccion critica no se pierde: queda
 * pendiente en su periferico y salta al volver a habilitarla.
 */
#include <LPC210x.H>
#include "hal_sc.h"

#define CPSR_I_BIT  0x80u 
#define VIC_TODAS  0xFFFFFFFFu

/*
uint32_t hal_sc_entrar(void){
	uint32_t estado = VICIntEnable;
	VICIntEnClr = VIC_TODAS;
	return estado;
}

void hal_sc_salir(uint32_t estado){
	VICIntEnable = estado;
}
*/

uint32_t hal_sc_entrar(void){
	uint32_t cpsr;
	__asm { MRS cpsr, CPSR }     // leer el registro de estado
	(void)__disable_irq();       // bit I = 1: IRQ deshabilitadas
	return cpsr & CPSR_I_BIT;
}

// Solo vuelve a habilitar las IRQ si estaban habilitadas al entrar
void hal_sc_salir(uint32_t estado){
	if (estado == 0u){
		(void)__enable_irq();
	}
}

