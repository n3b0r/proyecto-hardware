/* *****************************************************************************
 * Driver de botones (independiente del hardware)
 *
 * La RSI (drv_botones_rsi, en modo IRQ) solo deshabilita las interrupciones
 * de los botones y encola la pulsacion. Todo lo demas se hace en
 * drv_botones_actualizar, desde el lanzador, con un unico juego de alarmas
 * (evento privado s_ev_retardo) para todos los botones.
 */
#include "drv_botones.h"
#include "board.h"
#include "svc_GE.h"
#include "svc_alarma.h"

#ifdef DRV_BOTONES_TEST
	#define EXT_INT_INICIAR              test_ext_int_iniciar
	#define EXT_INT_CONFIG_PIN           test_ext_int_config_pin
	#define EXT_INT_HABILITAR            test_ext_int_habilitar
	#define EXT_INT_DESHABILITAR         test_ext_int_deshabilitar
	#define EXT_INT_ACTIVA               test_ext_int_activa
	#define EXT_INT_HABILITAR_DESPERTAR  test_ext_int_habilitar_despertar
#else
	#include "hal_ext_int.h"
	#define EXT_INT_INICIAR              hal_ext_int_iniciar
	#define EXT_INT_CONFIG_PIN           hal_ext_int_config_pin
	#define EXT_INT_HABILITAR            hal_ext_int_habilitar
	#define EXT_INT_DESHABILITAR         hal_ext_int_deshabilitar
	#define EXT_INT_ACTIVA               hal_ext_int_activa
	#define EXT_INT_HABILITAR_DESPERTAR  hal_ext_int_habilitar_despertar
#endif

#define PRIORIDAD_BOTONES  0u     /* el driver ve la pulsacion antes que la aplicacion */

typedef enum {
	e_esperando,      /* interrupciones habilitadas, sin pulsacion en curso */
	e_rebotes,        /* pulsado: esperando Trp a que pasen los rebotes */
	e_muestreo,       /* sigue pulsado: se mira cada Tep si se ha soltado */
	e_salida          /* soltado: esperando Trd a que pasen los rebotes */
} ESTADO_BOTONES_T;

static const HAL_GPIO_PIN_T s_pines[BUTTONS_NUMBER] = BUTTONS_LIST;

static drv_botones_cb_t  s_cb_a_llamar = 0;
static EVENTO_T          s_ev_pulsar = ev_VOID;
static EVENTO_T          s_ev_retardo = ev_VOID;
static ESTADO_BOTONES_T  s_estado = e_esperando;
static uint32_t          s_boton_actual = 0;
static volatile bool     s_ocupado = false;     /* lo pone la RSI, lo quita e_salida */

/* Numero de boton (1..N) del pin, o 0 si no es de un boton */
static uint32_t boton_de_pin(uint32_t pin){
	uint32_t i;
	for (i = 0; i < BUTTONS_NUMBER; i++){
		if (s_pines[i] == pin) return i + 1u;
	}
	return 0;
}

static void deshabilitar_todos(void){
	uint32_t i;
	for (i = 0; i < BUTTONS_NUMBER; i++) EXT_INT_DESHABILITAR(s_pines[i]);
}

/* Si al habilitar uno salta su interrupcion (sigue pulsado), la RSI ya los ha
 * deshabilitado todos para la nueva gestion: no se habilita ninguno mas */
static void habilitar_todos(void){
	uint32_t i;
	for (i = 0; i < BUTTONS_NUMBER && !s_ocupado; i++) EXT_INT_HABILITAR(s_pines[i]);
}

static void programar_retardo(bool periodica, uint32_t ms){
	svc_alarma_activar(svc_alarma_codificar(periodica, ms, 0), s_ev_retardo, 0);
}

/* Callback de hal_ext_int, en modo IRQ: solo avisa de la pulsacion */
static void drv_botones_rsi(uint32_t pin){
	uint32_t boton = boton_de_pin(pin);

	if (boton == 0 || s_ocupado) return;     /* ya hay una pulsacion en curso */
	s_ocupado = true;
	deshabilitar_todos();
	if (s_cb_a_llamar != 0) s_cb_a_llamar(s_ev_pulsar, boton);
}

uint32_t drv_botones_iniciar(drv_botones_cb_t cb_a_llamar, EVENTO_T ev_pulsar){
	uint32_t i;

	s_cb_a_llamar  = cb_a_llamar;
	s_ev_pulsar    = ev_pulsar;
	s_estado       = e_esperando;
	s_boton_actual = 0;
	s_ocupado      = false;

	s_ev_retardo = svc_GE_reservar_ID();
	(void)svc_GE_suscribir(s_ev_pulsar,  PRIORIDAD_BOTONES, drv_botones_actualizar);
	(void)svc_GE_suscribir(s_ev_retardo, PRIORIDAD_BOTONES, drv_botones_actualizar);

	EXT_INT_INICIAR(drv_botones_rsi);
	for (i = 0; i < BUTTONS_NUMBER; i++){
		(void)EXT_INT_CONFIG_PIN(s_pines[i]);
		EXT_INT_HABILITAR_DESPERTAR(s_pines[i]);
	}
	habilitar_todos();
	return BUTTONS_NUMBER;
}

void drv_botones_actualizar(EVENTO_T ID_evento, uint32_t auxData){
	if (ID_evento == s_ev_pulsar){
		if (s_estado == e_esperando){
			s_boton_actual = auxData;
			programar_retardo(false, DRV_BOTONES_TRP_MS);
			s_estado = e_rebotes;
		}
		return;
	}
	if (ID_evento != s_ev_retardo) return;

	switch (s_estado){
		case e_rebotes:                              /* pasados los rebotes de entrada */
			if (drv_botones_pulsado(s_boton_actual)){
				programar_retardo(true, DRV_BOTONES_TEP_MS);
				s_estado = e_muestreo;
			} else {
				programar_retardo(false, DRV_BOTONES_TRD_MS);
				s_estado = e_salida;
			}
			break;

		case e_muestreo:                             /* cada Tep: se ha soltado? */
			if (!drv_botones_pulsado(s_boton_actual)){
				programar_retardo(false, DRV_BOTONES_TRD_MS);   /* sustituye a la periodica */
				s_estado = e_salida;
			}
			break;

		case e_salida:                               /* pasados los rebotes de salida */
			s_estado = e_esperando;
			s_ocupado = false;                       /* antes de habilitar: si no, se perderia */
			habilitar_todos();                       /* una interrupcion que entre ya */
			break;

		default:
			break;
	}
}

bool drv_botones_pulsado(uint32_t boton){
	if (boton == 0 || boton > BUTTONS_NUMBER) return false;
	return EXT_INT_ACTIVA(s_pines[boton - 1u]);
}
