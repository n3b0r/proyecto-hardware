#ifndef SVC_ALARMA_H
#define SVC_ALARMA_H
 
#include <stdint.h>
#include <stdbool.h>
#include "rt_evento_t.h"
 
#include "config.h"      // activa SVC_ALARMA_TEST en MODO_TESTS
 
#define svc_ALARMAS_MAX        4u     // alarmas vivas a la vez
#define SVC_ALARMA_PERIODO_MS  10u    // periodo de la activacion periodica hardware, lo elegimos nosotros segun convenga
 
typedef void (*svc_alarma_cb_t)(uint32_t ID_evento, uint32_t auxData);
 

 // Reserva el evento de activacion periodica, suscribe svc_alarma_actualizar y arranca la activacion periodica hardware
void svc_alarma_iniciar(svc_alarma_cb_t cb_a_llamar);
 

 //codifica los parametros de una alarma
uint32_t svc_alarma_codificar(bool periodica, uint32_t retardo_ms, uint8_t flags7);
 

// Programa una alarma, retardo 0 -> cancela la alarma de ese ID_evento. Si ya hay una con ese ID_evento se reprograma.
void svc_alarma_activar(uint32_t alarma_flags, EVENTO_T ID_evento, uint32_t auxData);
 
// Tarea suscrita al evento periodico: avanza las alarmas y dispara las vencidas
void svc_alarma_actualizar(EVENTO_T ID_evento, uint32_t auxData);
 
#ifdef SVC_ALARMA_TEST
/** true si hubo overflow desde el ultimo svc_alarma_iniciar(). */
bool svc_alarma_hubo_overflow(void);
 
/** 0 si todo OK o mascara de bits con los chequeos fallidos (ver svc_alarma_test.c). */
uint32_t svc_alarma_test(void);
#endif
 
#endif 