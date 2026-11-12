/* *****************************************************************************
 * implementacion para cumplir el hal_gpio.h
 */

#include "nrf.h"

#include "hal_gpio.h"

/**
 * Permite emplear el GPIO y debe ser invocada antes
 * de poder llamar al resto de funciones de la biblioteca.
 */
void hal_gpio_iniciar(void){
	NRF_P0->DIRCLR = 0xFFFFFFFF;
}

/* *****************************************************************************
 * Acceso a los GPIOs
 */

/**
 * El gpio se configura como entrada o salida segun la direccion.
 */
void hal_gpio_sentido(HAL_GPIO_PIN_T gpio, hal_gpio_pin_dir_t direccion){
	if (direccion == HAL_GPIO_PIN_DIR_INPUT){
		NRF_P0->PIN_CNF[gpio] = 0;
	}
	else if (direccion == HAL_GPIO_PIN_DIR_OUTPUT){
		NRF_P0->PIN_CNF[gpio] = 1;
	}
}

/**
 * La funcion devuelve un entero (bool) con el valor del pin.
 */
uint32_t hal_gpio_leer(HAL_GPIO_PIN_T gpio){
	uint32_t masc = (1UL << gpio);
	return ((NRF_P0->IN & masc) != 0);
}

/**
 * Escribe en el gpio el valor.
 */
void hal_gpio_escribir(HAL_GPIO_PIN_T gpio, uint32_t valor){
	uint32_t masc = (1UL << gpio);

	if ((valor & 0x01) == 0) NRF_P0->OUTCLR = masc;
	else NRF_P0->OUTSET = masc;
}
