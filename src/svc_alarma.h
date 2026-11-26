/* *****************************************************************************
 * Servicio de alarmas (svc_alarma)
 *
 * A partir de una activacion periodica hardware cada SVC_ALARMA_PERIODO_MS
 * permite tener hasta svc_ALARMAS_MAX alarmas software a la vez. Cuando una
 * alarma vence se llama a cb_a_llamar(ID_evento, auxData), que normalmente
 * es rt_FIFO_encolar: el evento de la alarma entra en la cola.
 *
 * Cada alarma se identifica por su ID_evento (no puede haber dos alarmas del
 * mismo evento). Precision: un periodo de la activacion periodica; un retardo
 * que no sea multiplo del periodo se redondea hacia arriba.
 *
 * Formato de alarma_flags (svc_alarma_codificar):
 *   bit 31      1 = periodica (se repite), 0 = esporadica (salta una vez)
 *   bits 30..24 7 flags reservados para uso futuro
 *   bits 23..0  retardo en ms (maximo SVC_ALARMA_RETARDO_MAX_MS, unas 4,6 h)
 *
 * Overflow: si se programa una alarma nueva y no queda ninguna libre se anota
 * siempre, se marca el canal de error de svc_DIAGNOSTICO y se para en un
 * bucle infinito. En MODO_TESTS (SVC_ALARMA_TEST) solo se anota.
 */
#ifndef SVC_ALARMA_H
#define SVC_ALARMA_H

#include <stdint.h>
#include <stdbool.h>
#include "rt_evento_t.h"

#include "config.h"      // activa SVC_ALARMA_TEST en MODO_TESTS

#define svc_ALARMAS_MAX            8u          // alarmas vivas a la vez
#define SVC_ALARMA_PERIODO_MS      10u         // periodo de la activacion periodica hardware
#define SVC_ALARMA_RETARDO_MAX_MS  0x00FFFFFFu // 24 bits de retardo

/** Funcion a la que se avisa al vencer una alarma (normalmente rt_FIFO_encolar). */
typedef void (*svc_alarma_cb_t)(uint32_t ID_evento, uint32_t auxData);

/**
 * Vacia las alarmas, reserva el evento de la activacion periodica en svc_GE,
 * suscribe svc_alarma_actualizar a ese evento y arranca la activacion
 * periodica, que avisa a cb_a_llamar con ese evento cada SVC_ALARMA_PERIODO_MS.
 * Requiere svc_GE_iniciar() y drv_tiempo_iniciar() antes.
 */
void svc_alarma_iniciar(svc_alarma_cb_t cb_a_llamar);

/**
 * Empaqueta los parametros de una alarma en el formato de alarma_flags.
 * Un retardo mayor que SVC_ALARMA_RETARDO_MAX_MS se limita a ese maximo.
 */
uint32_t svc_alarma_codificar(bool periodica, uint32_t retardo_ms, uint8_t flags7);

/**
 * Programa la alarma del evento ID_evento con alarma_flags y auxData.
 * - Si ya habia una alarma de ese evento, se reprograma con los nuevos valores.
 * - Si el retardo es 0, se cancela la alarma de ese evento (si la habia).
 * - Si es nueva y no queda ninguna libre: overflow.
 * ev_VOID se ignora.
 */
void svc_alarma_activar(uint32_t alarma_flags, EVENTO_T ID_evento, uint32_t auxData);

/**
 * Tarea suscrita al evento de la activacion periodica (la llama el lanzador).
 * Descuenta un periodo a cada alarma activa y avisa a cb_a_llamar con las que
 * vencen. Las esporadicas se cancelan al saltar; las periodicas se recargan.
 * Ignora cualquier otro evento.
 */
void svc_alarma_actualizar(EVENTO_T ID_evento, uint32_t auxData);

/** true si ha habido overflow desde el ultimo svc_alarma_iniciar(). */
bool svc_alarma_hubo_overflow(void);

#ifdef SVC_ALARMA_TEST
/** 0 si todo OK o mascara de bits con los chequeos fallidos (ver svc_alarma_test.c). */
uint32_t svc_alarma_test(void);
#endif

#endif
