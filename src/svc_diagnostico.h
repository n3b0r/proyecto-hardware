/* *****************************************************************************
 * Servicio de diagnostico (svc_DIAGNOSTICO)
 *
 * Abstrae los monitores fisicos en canales de diagnostico. Cada modulo reserva
 * en su inicializacion los canales que necesita y los gestiona el mismo, asi
 * ningun modulo depende de un numero de monitor escrito a mano en otro sitio.
 *
 * El canal 1 se reserva en svc_DIAGNOSTICO_iniciar() como canal compartido de
 * error: cualquier modulo lo marca con svc_DIAGNOSTICO_error() y ya no se limpia.
 *
 * Si no quedan canales libres, svc_DIAGNOSTICO_reservar() devuelve
 * CANAL_INVALIDO y las operaciones sobre ese canal no hacen nada (el modulo
 * sigue funcionando, solo pierde la senyal de diagnostico).
 */
#ifndef SVC_DIAGNOSTICO_H
#define SVC_DIAGNOSTICO_H

#include <stdint.h>
#include <stdbool.h>

#include "config.h"      // activa SVC_DIAGNOSTICO_TEST en MODO_TESTS

#define DIAG_CANALES_MAX  8u      // como maximo se usan los monitores que tenga la placa

typedef uint32_t CANAL_T;
#define CANAL_INVALIDO  0u

typedef enum {
	DIAG_OK = 0,
	DIAG_ERR_NO_INICIADO,
	DIAG_ERR_CANAL_INVALIDO
} ERR_T;

/**
 * Inicia drv_monitor (todos los monitores a 0) y reserva el canal 1 de error.
 * Devuelve DIAG_ERR_NO_INICIADO si la placa no tiene monitores.
 * Requiere hal_gpio_iniciar() antes.
 */
ERR_T svc_DIAGNOSTICO_iniciar(void);

/**
 * Reserva el siguiente canal libre (2, 3, ...) para el modulo que lo pide.
 * Devuelve CANAL_INVALIDO si no quedan o el servicio no esta iniciado.
 */
CANAL_T svc_DIAGNOSTICO_reservar(void);

/** Pone a 1 un canal reservado (su monitor a nivel alto). */
ERR_T svc_DIAGNOSTICO_senyalar(CANAL_T canal);

/** Pone a 0 un canal reservado. El canal de error, una vez marcado, no se limpia. */
ERR_T svc_DIAGNOSTICO_limpiar(CANAL_T canal);

/** Marca de forma permanente el canal compartido de error (canal 1). */
void svc_DIAGNOSTICO_error(void);

#ifdef SVC_DIAGNOSTICO_TEST
/** true si el canal esta reservado y a 1 (solo para el test). */
bool svc_DIAGNOSTICO_esta_senyalado(CANAL_T canal);

/** 0 si todo OK o mascara de bits con los chequeos fallidos (ver svc_diagnostico_test.c). */
uint32_t svc_DIAGNOSTICO_test(void);
#endif

#endif
