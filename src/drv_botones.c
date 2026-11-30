/* *****************************************************************************
 * Driver de botones (independiente del hardware)
 *
 * La RSI (drv_botones_rsi, en modo IRQ) solo deshabilita las interrupciones
 * de los botones y encola la pulsacion. Todo lo demas se hace en
 * drv_botones_actualizar, desde el lanzador, con un unico juego de alarmas
 * (evento privado s_ev_retardo) para todos los botones.
 * 
 * Cambio de p5 respecto p4 -> el estado es por boton para poder apretar varios a la vez en el
 * proyecto final.
 */
#include "drv_botones.h"
#include "board.h"
#include "svc_GE.h"
#include "svc_alarma.h"

#ifdef DRV_BOTONES_TEST

	// hardware simulado del test( drv_botones_test.c)
	typedef void (*test_ext_int_cb_t)(uint32_t pin);
	void test_ext_int_iniciar(test_ext_int_cb_t f_callback);
	bool test_ext_int_config_pin(HAL_GPIO_PIN_T pin);
	void test_ext_int_habilitar(HAL_GPIO_PIN_T pin);
	void test_ext_int_deshabilitar(HAL_GPIO_PIN_T pin);
	bool test_ext_int_activa(HAL_GPIO_PIN_T pin);
	void test_ext_int_habilitar_despertar(HAL_GPIO_PIN_T pin);
	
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
	e_esperando,      /* interrupcion habilitada, sin pulsacion en curso */
	e_rebotes,        /* pulsado: esperando Trp a que pasen los rebotes */
	e_muestreo,       /* sigue pulsado: se mira cada Tep si se ha soltado */
	e_salida          /* soltado: esperando Trd a que pasen los rebotes */
} ESTADO_BOTONES_T;

static const HAL_GPIO_PIN_T s_pines[BUTTONS_NUMBER] = BUTTONS_LIST;

static drv_botones_cb_t  s_cb_a_llamar = 0;
static EVENTO_T          s_ev_pulsar = ev_VOID;
static EVENTO_T          s_ev_retardo = ev_VOID;
static bool              s_paso_activo = false;             /* alarma periodica en marcha */
static ESTADO_BOTONES_T  s_estado[BUTTONS_NUMBER];
static uint32_t          s_restante_ms[BUTTONS_NUMBER];     /* tiempo que le queda al estado */
static volatile bool     s_ocupado[BUTTONS_NUMBER];         /* lo pone la RSI, lo quita e_salida */

static void drv_botones_actualizar(EVENTO_T ID_evento, uint32_t auxData); // declaracion ya q la usa drv_botones_iniciar

/* Numero de boton (1..N) del pin, o 0 si no es de un boton */
static uint32_t boton_de_pin(uint32_t pin){
	uint32_t i;
	for (i = 0; i < BUTTONS_NUMBER; i++){
		if (s_pines[i] == pin) return i + 1u;
	}
	return 0;
}

/* Arranca la alarma periodica de los botones si no estaba ya en marcha */
static void arrancar_paso(void){
	if (s_paso_activo) return;
	svc_alarma_activar(svc_alarma_codificar(true, DRV_BOTONES_PASO_MS, 0), s_ev_retardo, 0);
	s_paso_activo = true;
}

/* Para la alarma periodica (retardo 0 = cancelar) */
static void parar_paso(void){
	svc_alarma_activar(svc_alarma_codificar(false, 0, 0), s_ev_retardo, 0);
	s_paso_activo = false;
}

/* Callback de hal_ext_int, en modo IRQ: solo avisa de la pulsacion */
static void drv_botones_rsi(uint32_t pin){
	uint32_t boton = boton_de_pin(pin);

	if (boton == 0 || s_ocupado[boton - 1u]) return;   /* ese boton ya se esta gestionando */
	s_ocupado[boton - 1u] = true;
	EXT_INT_DESHABILITAR(pin);
	if (s_cb_a_llamar != 0) s_cb_a_llamar(s_ev_pulsar, boton);
}

uint32_t drv_botones_iniciar(drv_botones_cb_t cb_a_llamar, EVENTO_T ev_pulsar){
	uint32_t i;

	s_cb_a_llamar = cb_a_llamar;
	s_ev_pulsar   = ev_pulsar;
	s_paso_activo = false;
	for (i = 0; i < BUTTONS_NUMBER; i++){
		s_estado[i]      = e_esperando;
		s_restante_ms[i] = 0;
		s_ocupado[i]     = false;
	}

	s_ev_retardo = svc_GE_reservar_ID();
	(void)svc_GE_suscribir(s_ev_pulsar,  PRIORIDAD_BOTONES, drv_botones_actualizar);
	(void)svc_GE_suscribir(s_ev_retardo, PRIORIDAD_BOTONES, drv_botones_actualizar);

	EXT_INT_INICIAR(drv_botones_rsi);
	for (i = 0; i < BUTTONS_NUMBER; i++){
		(void)EXT_INT_CONFIG_PIN(s_pines[i]);
		EXT_INT_HABILITAR_DESPERTAR(s_pines[i]);
	}
	for (i = 0; i < BUTTONS_NUMBER; i++){
		if (!s_ocupado[i]) EXT_INT_HABILITAR(s_pines[i]);
	}
	return BUTTONS_NUMBER;
}

/* Un boton ha agotado el tiempo de su estado: pasa al siguiente */
static void vencer(uint32_t i){
	switch (s_estado[i]){
		case e_rebotes:                              /* pasados los rebotes de entrada */
			if (EXT_INT_ACTIVA(s_pines[i])){
				s_estado[i] = e_muestreo;
				s_restante_ms[i] = DRV_BOTONES_TEP_MS;
			} else {
				s_estado[i] = e_salida;
				s_restante_ms[i] = DRV_BOTONES_TRD_MS;
			}
			break;

		case e_muestreo:                             /* cada Tep: se ha soltado? */
			if (EXT_INT_ACTIVA(s_pines[i])){
				s_restante_ms[i] = DRV_BOTONES_TEP_MS;
			} else {
				s_estado[i] = e_salida;
				s_restante_ms[i] = DRV_BOTONES_TRD_MS;
			}
			break;

		case e_salida:                               /* pasados los rebotes de salida */
			s_estado[i] = e_esperando;
			s_ocupado[i] = false;                    /* antes de habilitar: si no, se perderia */
			EXT_INT_HABILITAR(s_pines[i]);           /* una interrupcion que entre ya */
			break;

		default:
			break;
	}
}

static void drv_botones_actualizar(EVENTO_T ID_evento, uint32_t auxData){
	uint32_t i;
	bool alguno_activo = false;

	if (ID_evento == s_ev_pulsar){
		if (auxData == 0 || auxData > BUTTONS_NUMBER) return;
		i = auxData - 1u;
		if (s_estado[i] == e_esperando){
			s_estado[i] = e_rebotes;
			s_restante_ms[i] = DRV_BOTONES_TRP_MS;
			arrancar_paso();
		}
		return;
	}
	if (ID_evento != s_ev_retardo) return;

	for (i = 0; i < BUTTONS_NUMBER; i++){
		if (s_estado[i] == e_esperando) continue;
		if (s_restante_ms[i] > DRV_BOTONES_PASO_MS){
			s_restante_ms[i] -= DRV_BOTONES_PASO_MS;
		} else {
			vencer(i);
		}
		if (s_estado[i] != e_esperando) alguno_activo = true;
	}
	/* Si al rehabilitar salta otra pulsacion, ya esta en la cola y la arrancara */
	if (!alguno_activo) parar_paso();
}

bool drv_botones_pulsado(uint32_t boton){
	if (boton == 0 || boton > BUTTONS_NUMBER) return false;
	return EXT_INT_ACTIVA(s_pines[boton - 1u]);
}
