/* *****************************************************************************
 * Driver de secciones criticas (drv_sc)
 */
#include "drv_sc.h"
#include "hal_sc.h"

uint32_t drv_sc_entrar(void){
	return hal_sc_entrar();
}

void drv_sc_salir(uint32_t estado){
	hal_sc_salir(estado);
}
