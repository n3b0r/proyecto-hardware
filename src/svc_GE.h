#ifndef SVC_GE_H
#define SVC_GE_H
 
#include <stdint.h>
#include <stdbool.h>
#include "rt_evento_t.h"
 
//#define SVC_GE_TEST      // descomentar para compilar el test
 
#define rt_GE_MAX_SUSCRITOS  4u    /* tareas suscritas como maximo por evento */
 
// Funcion de una tarea
typedef void (*svc_GE_callback_t)(EVENTO_T ID_evento, uint32_t auxData);
 
// Vacia reservas y suscripciones
void svc_GE_iniciar(void);
 
// Reserva un ID de evento nuevo
EVENTO_T svc_GE_reservar_ID(void);
 
// suscribe f_callback al evento
bool svc_GE_suscribir(EVENTO_T ID_evento, uint8_t prioridad, svc_GE_callback_t f_callback);
 
//cancela la suscripcion y compacta la lista
bool svc_GE_cancelar(EVENTO_T ID_evento, svc_GE_callback_t f_callback);
 
#ifdef SVC_GE_TEST
/** true si ha habido overflow desde el ultimo svc_GE_iniciar(). */
bool svc_GE_hubo_overflow(void);
 
/** 0 si todo OK o mascara de bits con los chequeos fallidos (ver svc_GE_test.c). */
uint32_t svc_GE_test(void);
#endif
 
#endif
