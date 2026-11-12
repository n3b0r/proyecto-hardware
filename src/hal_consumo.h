/***************4
*
*/
#ifndef HAL_CONSUMO_H
#define HAL_CONSUMO_H
 
// Inicializa lo necesario para los modos de bajo consumo
void hal_consumo_iniciar(void);
 
// Espera de bajo consumo: la CPU para hasta la siguiente interrupcion. 
void hal_consumo_esperar(void);
 
// dormir
void hal_consumo_dormir(void);
 
#endif
