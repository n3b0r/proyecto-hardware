
#ifndef HAL_WDT_H
#define HAL_WDT_H

#include <stdint.h>


// Configura y arranca el Watchdog con un tiempo maximo sin alimentar.
 
void hal_WDT_iniciar(uint32_t timeout_ms);

// Alimenta el Watchdog 
void hal_WDT_feed(void);

#endif
