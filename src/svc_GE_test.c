/* ************
 *
 * Test automatico del servicio del gestor de eventos. Solo se compila con
 * SVC_GE_TEST (config.h, MODO_TESTS). Devuelve 0 si todo es correcto o una mascara:
 *   bit0 (1)    los IDs no se reservan en orden 1..EVENTOS_MAX
 *   bit1 (2)    no hay overflow al agotar los IDs, o lo hay antes
 *   bit2 (4)    se acepta suscribir a ev_VOID, a un evento no reservado o un callback nulo
 *   bit3 (8)    las tareas no se llaman en orden de prioridad / llegada
 *   bit4 (16)   no hay overflow al suscribir una tarea de mas, o lo hay antes
 *   bit5 (32)   cancelar no compacta bien o acepta una tarea no suscrita
 *   bit6 (64)   las tareas no reciben el ID y el auxData del evento
 *   bit7 (128)  una suscripcion repetida se duplica
 *   bit8 (256)  una tarea que se cancela durante el despacho hace saltar a otra
 *   bit9 (512)  iniciar no vacia reservas y suscripciones
 */
#include "svc_GE.h"

#ifdef SVC_GE_TEST

#define LOG_MAX 8u

static char     s_log[LOG_MAX + 1];      // letras de las tareas llamadas, en orden
static uint32_t s_log_n;
static EVENTO_T s_ultimo_id;
static uint32_t s_ultimo_aux;

static void log_reset(void){
	s_log_n = 0;
	s_log[0] = '\0';
}

static void log_anotar(char c, EVENTO_T id, uint32_t aux){
	if (s_log_n < LOG_MAX){
		s_log[s_log_n++] = c;
		s_log[s_log_n] = '\0';
	}
	s_ultimo_id = id;
	s_ultimo_aux = aux;
}

static bool log_es(const char *esperado){
	uint32_t i = 0;
	while (esperado[i] != '\0' && s_log[i] == esperado[i]) i++;
	return esperado[i] == '\0' && s_log[i] == '\0';
}

static void tarea_A(EVENTO_T id, uint32_t aux){ log_anotar('A', id, aux); }
static void tarea_B(EVENTO_T id, uint32_t aux){ log_anotar('B', id, aux); }
static void tarea_C(EVENTO_T id, uint32_t aux){ log_anotar('C', id, aux); }
static void tarea_D(EVENTO_T id, uint32_t aux){ log_anotar('D', id, aux); }
static void tarea_E(EVENTO_T id, uint32_t aux){ log_anotar('E', id, aux); }

/* Se cancela a si misma la primera vez que la llaman */
static void tarea_se_cancela(EVENTO_T id, uint32_t aux){
	log_anotar('X', id, aux);
	(void)svc_GE_cancelar(id, tarea_se_cancela);
}

uint32_t svc_GE_test(void){
	EVENTO_T ev1, ev2, ev;
	uint32_t i;
	uint32_t errores = 0;

	/* Reserva de IDs */
	svc_GE_iniciar();
	for (i = 1; i <= EVENTOS_MAX; i++){
		if (svc_GE_reservar_ID() != i) errores |= 1;
	}
	if (svc_GE_hubo_overflow()) errores |= 2;
	if (svc_GE_reservar_ID() != ev_VOID || !svc_GE_hubo_overflow()) errores |= 2;

	/* Iniciar vacia todo */
	svc_GE_iniciar();
	if (svc_GE_hubo_overflow()) errores |= 512;
	if (svc_GE_suscribir(1, 0, tarea_A)) errores |= 512;    // el 1 ya no esta reservado
	ev1 = svc_GE_reservar_ID();
	ev2 = svc_GE_reservar_ID();
	if (ev1 != 1 || ev2 != 2) errores |= 512;

	/* Suscripciones no validas */
	if (svc_GE_suscribir(ev_VOID, 0, tarea_A)) errores |= 4;
	if (svc_GE_suscribir(ev2 + 1, 0, tarea_A)) errores |= 4;
	if (svc_GE_suscribir(ev1, 0, 0))           errores |= 4;

	/* Orden: prioridad y, a igual prioridad, llegada -> B D A C */
	if (!svc_GE_suscribir(ev1, 2, tarea_A)) errores |= 8;
	if (!svc_GE_suscribir(ev1, 0, tarea_B)) errores |= 8;
	if (!svc_GE_suscribir(ev1, 2, tarea_C)) errores |= 8;
	if (!svc_GE_suscribir(ev1, 1, tarea_D)) errores |= 8;
	log_reset();
	svc_GE_despachar(ev1, 1234);
	if (!log_es("BDAC")) errores |= 8;
	if (s_ultimo_id != ev1 || s_ultimo_aux != 1234) errores |= 64;

	/* Repetida: no se duplica ni da overflow */
	if (!svc_GE_suscribir(ev1, 0, tarea_A) || svc_GE_hubo_overflow()) errores |= 128;
	log_reset();
	svc_GE_despachar(ev1, 0);
	if (!log_es("BDAC")) errores |= 128;

	/* Una de mas: overflow */
	if (svc_GE_suscribir(ev1, 0, tarea_E) || !svc_GE_hubo_overflow()) errores |= 16;

	/* Cancelar compacta: quitar D -> B A C; cancelar una no suscrita falla */
	if (!svc_GE_cancelar(ev1, tarea_D)) errores |= 32;
	if (svc_GE_cancelar(ev1, tarea_D))  errores |= 32;
	if (svc_GE_cancelar(ev2, tarea_A))  errores |= 32;
	log_reset();
	svc_GE_despachar(ev1, 0);
	if (!log_es("BAC")) errores |= 32;

	/* Tras cancelar vuelve a haber sitio: E entra con prioridad 1 -> B E A C */
	if (!svc_GE_suscribir(ev1, 1, tarea_E)) errores |= 32;
	log_reset();
	svc_GE_despachar(ev1, 0);
	if (!log_es("BEAC")) errores |= 32;

	/* Eventos independientes y una tarea que se cancela durante el despacho */
	if (!svc_GE_suscribir(ev2, 0, tarea_se_cancela)) errores |= 256;
	if (!svc_GE_suscribir(ev2, 1, tarea_A))          errores |= 256;
	if (!svc_GE_suscribir(ev2, 2, tarea_B))          errores |= 256;
	log_reset();
	svc_GE_despachar(ev2, 7);
	if (!log_es("XAB") || s_ultimo_id != ev2 || s_ultimo_aux != 7) errores |= 256;
	log_reset();
	svc_GE_despachar(ev2, 7);
	if (!log_es("AB")) errores |= 256;

	/* Despachar un evento sin suscritos o no reservado no llama a nadie */
	ev = svc_GE_reservar_ID();
	log_reset();
	svc_GE_despachar(ev, 0);
	svc_GE_despachar(ev_VOID, 0);
	svc_GE_despachar(EVENTOS_MAX, 0);
	if (s_log_n != 0) errores |= 4;

	/* Dejar el servicio limpio para el resto del programa */
	svc_GE_iniciar();
	return errores;
}

#else
/* Sin SVC_GE_TEST este fichero queda vacio: evita el aviso de unidad vacia */
typedef int svc_GE_test_vacio_t;
#endif
