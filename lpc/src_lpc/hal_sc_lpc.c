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
 *
 * Ventana de error: entre leer VICIntEnable y escribir VICIntEnClr (dos
 * instrucciones) puede entrar una RSI. Si esa RSI deshabilita su propia fuente
 * (las de los botones lo hacen), al salir se volveria a habilitar. Como mucho
 * provoca una interrupcion de boton de mas, que drv_botones ignora porque ya
 * tiene una pulsacion en curso.
 */
#include <LPC210x.H>
#include "hal_sc.h"

#define VIC_TODAS  0xFFFFFFFFu

uint32_t hal_sc_entrar(void){
	uint32_t estado = VICIntEnable;
	VICIntEnClr = VIC_TODAS;
	return estado;
}

void hal_sc_salir(uint32_t estado){
	VICIntEnable = estado;
}
