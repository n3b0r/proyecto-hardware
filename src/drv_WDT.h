
#ifndef DRV_WDT_H
#define DRV_WDT_H

#include <stdint.h>

// Inicia y arranca el Watchdog del sistema.
void drv_WDT_iniciar(uint32_t sec);


//  Alimenta el Watchdog para reiniciar la cuenta atras.
void drv_WDT_alimentar(void);

#endif
