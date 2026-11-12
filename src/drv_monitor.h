/****************
*
*/

#ifndef DRV_MONITOR_H
#define DRV_MONITOR_H
 
#include <stdint.h>
 
/*
 * inicia los monitores
 * necesita haber llamado antes a hal_gpio_iniciar()
*/
uint32_t drv_monitor_iniciar(void);
 
/*
 * Pone a 1 el monitor id, si id no valido no hace nada. 
 */
void drv_monitor_marcar(uint32_t id);
 
/*
 * Pone a 0 el monitor id, si id no valido no hace nada.
 */
void drv_monitor_desmarcar(uint32_t id);
 
#endif
