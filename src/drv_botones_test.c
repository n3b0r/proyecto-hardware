/* ************
 *
 * Test automatico del driver de botones 
 * Solo se compila con DRV_BOTONES_TEST (config.h, MODO_TESTS). El hardware
 * (hal_ext_int) se sustituye por una simulacion: pulsar() hace lo que haria la
 * RSI real y los periodos de la activacion periodica se simulan a mano, como
 * en el test de rt_GE.
 * Devuelve 0 si todo es correcto o una mascara:
 *   bit0 (1)    iniciar no configura, habilita y prepara para despertar todos los botones
 *   bit1 (2)    una pulsacion no deshabilita su boton, deshabilita otros o no avisa con su numero
 *   bit2 (4)    los rebotes o mantener pulsado generan mas avisos
 *   bit3 (8)    drv_botones_pulsado no refleja el estado del boton
 *   bit4 (16)   el boton se vuelve a habilitar antes de soltar o antes de pasar Trd
 *   bit5 (32)   el boton no se vuelve a habilitar despues de soltar
 *   bit6 (64)   otro boton pulsado durante la gestion no se avisa (pulsaciones simultaneas)
 *   bit7 (128)  tras terminar, una nueva pulsacion no funciona
 *   bit8 (256)  una pulsacion mas corta que Trp no termina bien
 *   bit9 (512)  un boton que sigue pulsado al rehabilitar no se avisa de nuevo
 *   bit10 (1024) todos los botones pulsados a la vez no generan un aviso cada uno
 */
#include "drv_botones.h"
#include "board.h"
#include "rt_GE.h"
#include "rt_fifo.h"
#include "svc_GE.h"
#include "svc_alarma.h"
#include "drv_tiempo.h"

#ifdef DRV_BOTONES_TEST
typedef void (*test_ext_int_cb_t)(uint32_t pin);

#define PINES_MAX             32u
#define EV_PERIODICO_ALARMAS  1u
#define PERIODOS(ms)          (((ms) + SVC_ALARMA_PERIODO_MS - 1u) / SVC_ALARMA_PERIODO_MS)

/* ---- Hardware simulado ---------------------------------------------------- */
static test_ext_int_cb_t s_rsi = 0;
static bool s_configurado[PINES_MAX];
static bool s_habilitado[PINES_MAX];
static bool s_despertar[PINES_MAX];
static bool s_pulsado[PINES_MAX];

void test_ext_int_iniciar(test_ext_int_cb_t f_callback){ s_rsi = f_callback; }
bool test_ext_int_config_pin(HAL_GPIO_PIN_T pin){ s_configurado[pin] = true; return true; }
/* Como en el LPC (por nivel): si se habilita con el boton pulsado, salta ya */
void test_ext_int_habilitar(HAL_GPIO_PIN_T pin){
	s_habilitado[pin] = true;
	if (s_pulsado[pin]){
		s_habilitado[pin] = false;
		if (s_rsi != 0) s_rsi(pin);
	}
}
void test_ext_int_deshabilitar(HAL_GPIO_PIN_T pin){ s_habilitado[pin] = false; }
bool test_ext_int_activa(HAL_GPIO_PIN_T pin){ return s_pulsado[pin]; }
void test_ext_int_habilitar_despertar(HAL_GPIO_PIN_T pin){ s_despertar[pin] = true; }

/* Pulsar: si la interrupcion esta habilitada, la RSI la deshabilita y avisa */
static void pulsar(HAL_GPIO_PIN_T pin){
	s_pulsado[pin] = true;
	if (s_habilitado[pin]){
		s_habilitado[pin] = false;
		if (s_rsi != 0) s_rsi(pin);
	}
}

static void soltar(HAL_GPIO_PIN_T pin){
	s_pulsado[pin] = false;
}

/* ---- Aplicacion de prueba --------------------------------------------------- */
static uint32_t s_avisos;
static uint32_t s_ultimo_boton;
static uint32_t s_avisos_boton[BUTTONS_NUMBER + 1u];

static void tarea_app(EVENTO_T id, uint32_t aux){
	(void)id;
	s_avisos++;
	s_ultimo_boton = aux;
	if (aux <= BUTTONS_NUMBER) s_avisos_boton[aux]++;
}

static void tratar_pendientes(void){
	while (rt_GE_tratar_un_evento()) { }
}

static void pasar_periodos(uint32_t n){
	while (n-- > 0){
		rt_FIFO_encolar(EV_PERIODICO_ALARMAS, 0);
		tratar_pendientes();
	}
}

static bool todos_habilitados(bool valor){
	static const HAL_GPIO_PIN_T pines[BUTTONS_NUMBER] = BUTTONS_LIST;
	uint32_t i;
	for (i = 0; i < BUTTONS_NUMBER; i++){
		if (s_habilitado[pines[i]] != valor) return false;
	}
	return true;
}

/* Mantiene soltado hasta que vuelve a esperando (como mucho Tep + Trd) */
static void esperar_fin(void){
	pasar_periodos(PERIODOS(DRV_BOTONES_TEP_MS) + PERIODOS(DRV_BOTONES_TRD_MS) + 1u);
}

uint32_t drv_botones_test(void){
	static const HAL_GPIO_PIN_T pines[BUTTONS_NUMBER] = BUTTONS_LIST;
	const HAL_GPIO_PIN_T pin_a = pines[0];        /* boton 1 */
	const HAL_GPIO_PIN_T pin_b = pines[1];        /* boton 2 */
	EVENTO_T ev_pulsar;
	uint32_t i;
	uint32_t errores = 0;

	for (i = 0; i < PINES_MAX; i++){
		s_configurado[i] = false; s_habilitado[i] = false;
		s_despertar[i] = false;   s_pulsado[i] = false;
	}
	for (i = 0; i <= BUTTONS_NUMBER; i++) s_avisos_boton[i] = 0;
	s_avisos = 0;
	s_ultimo_boton = 0;

	rt_GE_iniciar(0);
	drv_tiempo_periodico_ms(0, 0, 0);            /* el test simula los periodos */
	ev_pulsar = svc_GE_reservar_ID();
	(void)svc_GE_suscribir(ev_pulsar, 1, tarea_app);

	/* Iniciar */
	if (drv_botones_iniciar(rt_FIFO_encolar, ev_pulsar) != BUTTONS_NUMBER) errores |= 1;
	for (i = 0; i < BUTTONS_NUMBER; i++){
		if (!s_configurado[pines[i]] || !s_despertar[pines[i]]) errores |= 1;
	}
	if (!todos_habilitados(true)) errores |= 1;

	/* Pulsar el boton 2: solo se deshabilita el 2 y la app recibe un aviso con un 2 */
	pulsar(pin_b);
	if (s_habilitado[pin_b] || !s_habilitado[pin_a]) errores |= 2;
	tratar_pendientes();
	if (s_avisos != 1 || s_ultimo_boton != 2) errores |= 2;
	if (!drv_botones_pulsado(2) || drv_botones_pulsado(1)) errores |= 8;

	/* Rebotes durante Trp y mantener pulsado mucho rato: ningun aviso mas */
	soltar(pin_b); pulsar(pin_b); soltar(pin_b); pulsar(pin_b);
	if (s_rsi != 0) s_rsi(pin_b);                /* interrupcion repetida del mismo boton */
	pasar_periodos(PERIODOS(DRV_BOTONES_TRP_MS) + 20u);
	if (s_avisos != 1) errores |= 4;
	if (s_habilitado[pin_b]) errores |= 16;

	/* Otro boton durante la gestion del 2: SI se avisa (dos jugadores a la vez) */
	pulsar(pin_a);
	tratar_pendientes();
	if (s_avisos != 2 || s_ultimo_boton != 1) errores |= 64;
	soltar(pin_a);
	pasar_periodos(PERIODOS(DRV_BOTONES_TRP_MS));
	esperar_fin();
	if (!s_habilitado[pin_a]) errores |= 64;     /* el 1 termina aunque el 2 siga pulsado */
	if (s_habilitado[pin_b]) errores |= 16;

	/* Soltar el 2: sigue deshabilitado durante Trd, luego se habilita */
	soltar(pin_b);
	if (drv_botones_pulsado(2)) errores |= 8;
	pasar_periodos(1);
	if (s_habilitado[pin_b]) errores |= 16;
	esperar_fin();
	if (!todos_habilitados(true)) errores |= 32;

	/* Nueva pulsacion tras terminar: funciona */
	pulsar(pin_a);
	tratar_pendientes();
	if (s_avisos != 3 || s_ultimo_boton != 1) errores |= 128;
	soltar(pin_a);
	pasar_periodos(PERIODOS(DRV_BOTONES_TRP_MS));
	esperar_fin();
	if (!todos_habilitados(true)) errores |= 128;

	/* Pulsacion mas corta que Trp: un aviso y vuelve a habilitar */
	pulsar(pin_b);
	tratar_pendientes();
	soltar(pin_b);
	pasar_periodos(PERIODOS(DRV_BOTONES_TRP_MS));
	esperar_fin();
	if (s_avisos != 4 || !todos_habilitados(true)) errores |= 256;

	/* Como en el LPC (por nivel): si al rehabilitar sigue pulsado, salta otra vez */
	pulsar(pin_b);
	tratar_pendientes();                          /* aviso 5 */
	soltar(pin_b);
	pasar_periodos(PERIODOS(DRV_BOTONES_TRP_MS)); /* e_salida */
	s_pulsado[pin_b] = true;                      /* vuelve a estar pulsado sin flanco */
	esperar_fin();                                /* al rehabilitar: aviso 6 */
	if (s_avisos != 6 || s_ultimo_boton != 2 || s_habilitado[pin_b]) errores |= 512;
	soltar(pin_b);
	pasar_periodos(PERIODOS(DRV_BOTONES_TRP_MS));
	esperar_fin();
	if (!todos_habilitados(true)) errores |= 512;

	/* Todos los botones a la vez: un aviso por boton */
	for (i = 0; i <= BUTTONS_NUMBER; i++) s_avisos_boton[i] = 0;
	for (i = 0; i < BUTTONS_NUMBER; i++) pulsar(pines[i]);
	tratar_pendientes();
	for (i = 1; i <= BUTTONS_NUMBER; i++){
		if (s_avisos_boton[i] != 1) errores |= 1024;
	}
	for (i = 0; i < BUTTONS_NUMBER; i++) soltar(pines[i]);
	pasar_periodos(PERIODOS(DRV_BOTONES_TRP_MS));
	esperar_fin();
	if (!todos_habilitados(true)) errores |= 1024;

	/* Dejar el runtime limpio */
	rt_FIFO_inicializar();
	svc_GE_iniciar();
	return errores;
}

#else
/* Sin DRV_BOTONES_TEST este fichero queda vacio: evita el aviso de unidad vacia */
typedef int drv_botones_test_vacio_t;
#endif
