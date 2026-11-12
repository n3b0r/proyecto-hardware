/***********
*
*/
#include "drv_monitor.h"
#include "hal_gpio.h"
#include "board.h"
 
// pines de los monitores el id de monitor n corresponde a s_monitores[n-1]
static const HAL_GPIO_PIN_T s_monitores[MONITOR_NUMBER] = {
	MONITOR1, MONITOR2, MONITOR3, MONITOR4
};
 
uint32_t drv_monitor_iniciar(void){
	uint32_t i;
 
	for (i = 0; i < MONITOR_NUMBER; i++){
		hal_gpio_sentido(s_monitores[i], HAL_GPIO_PIN_DIR_OUTPUT);
		hal_gpio_escribir(s_monitores[i], 0);
	}
	return MONITOR_NUMBER;
}
 
void drv_monitor_marcar(uint32_t id){
	if (id == 0 || id > MONITOR_NUMBER){
		return;
	}
	hal_gpio_escribir(s_monitores[id - 1], 1);
}
 
void drv_monitor_desmarcar(uint32_t id){
		if (id == 0 || id > MONITOR_NUMBER){
		return;
	}
	hal_gpio_escribir(s_monitores[id - 1], 0);
}
