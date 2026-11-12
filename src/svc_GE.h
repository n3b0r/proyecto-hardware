/* *****************************************************************************
 * Servicio del gestor de eventos (svc_GE)
 *
 * - Reparte los identificadores de evento: cada modulo reserva en su
 *   inicializacion los que necesita (1..EVENTOS_MAX). ev_VOID no se reparte.
 * - Guarda que tareas estan suscritas a cada evento, ordenadas por prioridad
 *   (0 la mas prioritaria; a igual prioridad, por orden de llegada).
 * - svc_GE_despachar() llama a las tareas suscritas a un evento. La usa el
 *   lanzador de rt_GE al sacar cada evento de la cola.
 *
 * Overflow: si se agotan los IDs o no caben mas tareas en un evento se anota
 * siempre, se marca el canal de error de svc_DIAGNOSTICO y se para en un
 * bucle infinito. En MODO_TESTS (SVC_GE_TEST) solo se anota.
 */
#ifndef SVC_GE_H
#define SVC_GE_H

#include <stdint.h>
#include <stdbool.h>
#include "rt_evento_t.h"

#include "config.h"      // activa SVC_GE_TEST en MODO_TESTS

#define rt_GE_MAX_SUSCRITOS  4u    /* tareas suscritas como maximo por evento */

/** Funcion de una tarea: recibe el evento y su dato auxiliar. */
typedef void (*svc_GE_callback_t)(EVENTO_T ID_evento, uint32_t auxData);

/** Vacia las reservas de IDs, las suscripciones y la marca de overflow. */
void svc_GE_iniciar(void);

/**
 * Reserva un ID de evento nuevo (1, 2, ... EVENTOS_MAX, en ese orden).
 * Si ya no quedan: overflow (en los tests devuelve ev_VOID).
 */
EVENTO_T svc_GE_reservar_ID(void);

/**
 * Suscribe la tarea f_callback al evento con la prioridad dada (0 la mas alta).
 * Devuelve false si el evento no esta reservado o el callback es nulo.
 * Si la tarea ya estaba suscrita no la duplica y devuelve true.
 * Si no cabe: overflow (en los tests devuelve false).
 */
bool svc_GE_suscribir(EVENTO_T ID_evento, uint8_t prioridad, svc_GE_callback_t f_callback);

/**
 * Quita la tarea f_callback del evento y compacta la lista.
 * Devuelve false si no estaba suscrita.
 */
bool svc_GE_cancelar(EVENTO_T ID_evento, svc_GE_callback_t f_callback);

/**
 * Llama, en orden de prioridad, a todas las tareas suscritas al evento
 * pasandoles ID_evento y auxData. Si el evento no esta reservado no hace nada.
 */
void svc_GE_despachar(EVENTO_T ID_evento, uint32_t auxData);

/** true si ha habido overflow desde el ultimo svc_GE_iniciar(). */
bool svc_GE_hubo_overflow(void);

#ifdef SVC_GE_TEST
/** 0 si todo OK o mascara de bits con los chequeos fallidos (ver svc_GE_test.c). */
uint32_t svc_GE_test(void);
#endif

#endif
