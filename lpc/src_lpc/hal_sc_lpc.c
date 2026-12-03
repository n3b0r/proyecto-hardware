/* *****************************************************************************
 * HAL de secciones criticas para LPC2105
 *
 * Startup.s deja el programa en modo System (privilegiado, comparte pila con
 * User), asi que se puede cambiar el bit I del CPSR con __disable_irq():
 *   - entrar: se guarda el bit I tal y como estaba y se deshabilitan las IRQ.
 *   - salir: solo se vuelven a habilitar si estaban habilitadas al entrar, asi
 *     que si ya estaban deshabilitadas siguen igual.
 * Si se volviese a modo User, __disable_irq() no tendria efecto.
 * Una interrupcion que llegue durante la seccion critica no se pierde: queda
 * pendiente en el VIC y salta al volver a habilitarlas.
 */
#include <LPC210x.H>
#include "hal_sc.h"

#define CPSR_I_BIT  0x80u

uint32_t hal_sc_entrar(void){
	uint32_t estado;
	__asm { MRS estado, CPSR }   // leer el registro de estado
	(void)__disable_irq();       // bit I = 1: IRQ deshabilitadas
	return estado & CPSR_I_BIT;
}

// Solo vuelve a habilitar las IRQ si estaban habilitadas al entrar
void hal_sc_salir(uint32_t estado){
	if (estado == 0u){
		(void)__enable_irq();
	}
}
