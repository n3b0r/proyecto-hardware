/* *****************************************************************************
 * Driver de botones (independiente del hardware)
 *
 * Gestiona las pulsaciones de los botones de la placa (board.h) sobre
 * hal_ext_int, con una maquina de estados POR BOTON y el servicio de alarmas
 * para salvar los rebotes:
 *
 *   e_esperando --pulsacion--> e_rebotes --Trp--> e_muestreo --suelto--> e_salida --Trd--> e_esperando
 *                                                 (mira cada Tep)
 *
 * Al pulsar un boton se deshabilita SOLO su interrupcion y se encola ev_pulsar
 * con auxData = numero de boton (1..BUTTONS_NUMBER). Los demas botones siguen
 * funcionando: varios jugadores pueden pulsar a la vez (P5, LED Race). Al
 * terminar se borra la interrupcion pendiente del boton y se vuelve a habilitar.
 * Los tiempos se cuentan con una unica alarma periodica de DRV_BOTONES_PASO_MS,
 * activa solo mientras hay alguna pulsacion en curso.
 */
#ifndef DRV_BOTONES_H
#define DRV_BOTONES_H

#include <stdint.h>
#include <stdbool.h>
#include "rt_evento_t.h"
#include "hal_gpio.h"

#include "config.h"      // activa DRV_BOTONES_TEST en MODO_TESTS

#define DRV_BOTONES_TRP_MS  30u    /* rebotes al pulsar */
#define DRV_BOTONES_TEP_MS  50u    /* muestreo mientras sigue pulsado */
#define DRV_BOTONES_TRD_MS  30u    /* rebotes al soltar */
#define DRV_BOTONES_PASO_MS 10u    /* paso de la alarma periodica que descuenta los tiempos */

/** Funcion a la que avisa el driver (normalmente rt_FIFO_encolar). */
typedef void (*drv_botones_cb_t)(uint32_t ID_evento, uint32_t auxData);

/**
 * Configura los botones de la placa como interrupciones externas (y como
 * fuente para despertar), reserva el evento privado de sus alarmas y suscribe
 * drv_botones_actualizar a ese evento y a ev_pulsar.
 * Cada pulsacion se avisa con cb_a_llamar(ev_pulsar, numero de boton),
 * devulve el num de botones
 */
uint32_t drv_botones_iniciar(drv_botones_cb_t cb_a_llamar, EVENTO_T ev_pulsar);

/*
 * Tarea de la maquina de estados, suscrita a ev_pulsar y al evento de
 * retardo del driver (la llama el lanzador).
 */
void drv_botones_actualizar(EVENTO_T ID_evento, uint32_t auxData);

/* true si el boton (1..BUTTONS_NUMBER) esta pulsado ahora mismo. */
bool drv_botones_pulsado(uint32_t boton);

#ifdef DRV_BOTONES_TEST
/* En el test el hardware se sustituye por una simulacion (drv_botones_test.c) */
typedef void (*test_ext_int_cb_t)(uint32_t pin);
void test_ext_int_iniciar(test_ext_int_cb_t f_callback);
bool test_ext_int_config_pin(HAL_GPIO_PIN_T pin);
void test_ext_int_habilitar(HAL_GPIO_PIN_T pin);
void test_ext_int_deshabilitar(HAL_GPIO_PIN_T pin);
bool test_ext_int_activa(HAL_GPIO_PIN_T pin);
void test_ext_int_habilitar_despertar(HAL_GPIO_PIN_T pin);

/** 0 si todo OK o mascara de bits con los chequeos fallidos (ver drv_botones_test.c). */
uint32_t drv_botones_test(void);
#endif

#endif
