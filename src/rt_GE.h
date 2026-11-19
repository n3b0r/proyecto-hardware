/* *****************************************************************************
 * Run-time: gestor de eventos (rt_GE)
 *
 * - rt_GE_iniciar() deja listo todo el runtime: cola de eventos, servicio de
 *   gestion de eventos y servicio de alarmas (que avisa encolando en la cola).
 * - rt_GE_lanzador() es el bucle principal: saca los eventos de la cola y los
 *   reparte a las tareas suscritas; si no hay ninguno, la CPU espera (idle).
 * - Inactividad: si pasan rt_GE_TIMEOUT_INACTIVIDAD_MS sin ningun evento de
 *   usuario, se llama a la funcion f_antes_de_dormir de la aplicacion y se
 *   pone el sistema a dormir (power-down / system off).
 *
 * En MODO_TESTS (RT_GE_TEST) no se duerme de verdad: solo se cuenta, para que
 * el test pueda comprobarlo sin apagar la placa.
 */
#ifndef RT_GE_H
#define RT_GE_H

#include <stdint.h>
#include <stdbool.h>
#include "rt_evento_t.h"

#include "config.h"      // activa RT_GE_TEST en MODO_TESTS

#define rt_GE_TIMEOUT_INACTIVIDAD_MS  20000u   // sin eventos de usuario -> dormir
#define rt_GE_TIMEOUT_WDT_S              5u    // sin volver al bucle principal -> reinicio
                                                // Mayor que lo que tarda Keil en grabar la flash del nRF:
                                                // un reinicio por software no para el WDT, y si salta a
                                                // mitad de la grabacion la deja a medias.

/** Funcion de la aplicacion que deja el sistema listo para dormir (p.e. apagar LEDs). */
typedef void (*rt_GE_f_antes_de_dormir_t)(void);

/**
 * Inicia la cola de eventos, svc_GE y svc_alarma (con rt_FIFO_encolar como
 * aviso), reserva el evento de inactividad y arranca su alarma.
 * f_antes_de_dormir puede ser nula. Requiere drv_tiempo, svc_DIAGNOSTICO y
 * drv_consumo iniciados antes (lo hace main).
 */
void rt_GE_iniciar(rt_GE_f_antes_de_dormir_t f_antes_de_dormir);

/**
 * Declara ev como evento de usuario: cada vez que se trate se reinicia la
 * cuenta de inactividad. rt_GE se suscribe con la prioridad mas baja, asi
 * que las tareas de la aplicacion lo reciben antes.
 * Devuelve false si ev no esta reservado.
 */
bool rt_GE_registrar_evento_usuario(EVENTO_T ev);

/**
 * Bucle principal del runtime. No retorna: arranca el watchdog, y en cada
 * vuelta lo alimenta, trata los eventos de la cola en orden y, cuando no
 * queda ninguno, pone la CPU en espera. La activacion periodica de las
 * alarmas despierta a la CPU cada SVC_ALARMA_PERIODO_MS, muy por debajo del
 * tiempo del watchdog.
 */
void rt_GE_lanzador(void);

#ifdef RT_GE_TEST
/** Trata un evento de la cola si lo hay. Devuelve false si estaba vacia. */
bool rt_GE_tratar_un_evento(void);

/** Veces que se ha llegado a dormir desde rt_GE_iniciar(). */
uint32_t rt_GE_veces_dormido(void);

/** 0 si todo OK o mascara de bits con los chequeos fallidos (ver rt_GE_test.c). */
uint32_t rt_GE_test(void);
#endif

#endif
