/* ************
 *
 * Test automatico del servicio de diagnostico. Solo se compila con
 * SVC_DIAGNOSTICO_TEST definido en svc_diagnostico.h. Supone una placa con
 * 4 monitores (LPC2105 y nRF52840DK). Devuelve 0 si todo es correcto o una mascara:
 *   bit0 (1)   iniciar no devuelve DIAG_OK
 *   bit1 (2)   los canales no se reservan en orden (2, 3, 4)
 *   bit2 (4)   se reserva un canal cuando ya no quedan
 *   bit3 (8)   senyalar/limpiar no cambian el estado del canal
 *   bit4 (16)  se acepta un canal invalido o no reservado
 *   bit5 (32)  el canal de error no queda marcado o se puede limpiar
 *   bit6 (64)  un canal se ve afectado por la operacion sobre otro
 */
#include "svc_diagnostico.h"

#ifdef SVC_DIAGNOSTICO_TEST

uint32_t svc_DIAGNOSTICO_test(void){
	CANAL_T c2, c3, c4;
	uint32_t errores = 0;

	if (svc_DIAGNOSTICO_iniciar() != DIAG_OK) errores |= 1;

	/* Reserva: el 1 es el de error, el resto en orden hasta agotarse */
	c2 = svc_DIAGNOSTICO_reservar();
	c3 = svc_DIAGNOSTICO_reservar();
	c4 = svc_DIAGNOSTICO_reservar();
	if (c2 != 2 || c3 != 3 || c4 != 4) errores |= 2;
	if (svc_DIAGNOSTICO_reservar() != CANAL_INVALIDO) errores |= 4;

	/* Senyalar y limpiar */
	if (svc_DIAGNOSTICO_senyalar(c3) != DIAG_OK || !svc_DIAGNOSTICO_esta_senyalado(c3)) errores |= 8;
	if (svc_DIAGNOSTICO_esta_senyalado(c2) || svc_DIAGNOSTICO_esta_senyalado(c4))      errores |= 64;
	if (svc_DIAGNOSTICO_limpiar(c3) != DIAG_OK || svc_DIAGNOSTICO_esta_senyalado(c3))  errores |= 8;

	/* Canales no validos */
	if (svc_DIAGNOSTICO_senyalar(CANAL_INVALIDO) != DIAG_ERR_CANAL_INVALIDO) errores |= 16;
	if (svc_DIAGNOSTICO_senyalar(5) != DIAG_ERR_CANAL_INVALIDO)              errores |= 16;
	if (svc_DIAGNOSTICO_limpiar(99) != DIAG_ERR_CANAL_INVALIDO)              errores |= 16;

	/* Canal de error: queda marcado y no se puede limpiar */
	svc_DIAGNOSTICO_error();
	if (!svc_DIAGNOSTICO_esta_senyalado(1)) errores |= 32;
	(void)svc_DIAGNOSTICO_limpiar(1);
	if (!svc_DIAGNOSTICO_esta_senyalado(1)) errores |= 32;
	if (svc_DIAGNOSTICO_esta_senyalado(c2) || svc_DIAGNOSTICO_esta_senyalado(c3) ||
	    svc_DIAGNOSTICO_esta_senyalado(c4)) errores |= 64;

	/* Dejar el servicio limpio para el resto del programa */
	(void)svc_DIAGNOSTICO_iniciar();
	return errores;
}

#else
/* Sin SVC_DIAGNOSTICO_TEST este fichero queda vacio: evita el aviso de unidad vacia */
typedef int svc_diagnostico_test_vacio_t;
#endif
