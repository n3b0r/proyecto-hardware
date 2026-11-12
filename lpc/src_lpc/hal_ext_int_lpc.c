/* *****************************************************************************
 * HAL de interrupciones externas para LPC2105
 *
 * Tres lineas: EINT0 en P0.16, EINT1 en P0.14 y EINT2 en P0.15 (PINSEL0/1,
 * capitulo 7 del manual). El simulador no tiene EXTMODE ni EXTPOLAR, asi que
 * trabajan con el valor por defecto: por nivel y activas a baja.
 * En modo nivel el flag de EXTINT no se puede borrar mientras el pin siga a 0;
 * hal_ext_int_activa() lo usa para saber si el boton sigue pulsado.
 *
 * VIC: fuentes 14, 15 y 16; se usan los slots vectorizados 2, 3 y 4
 * (el 0 y el 1 son de los temporizadores, hal_tiempo_lpc.c).
 */
#include <LPC210x.H>
#include "hal_ext_int.h"

#define EINT_NINGUNA      3u          /* el pin no es de interrupcion externa */
#define VIC_FUENTE_EINT0  14u         /* EINT0..2 son las fuentes 14..16 del VIC */
#define VIC_SLOT_EINT0    2u          /* slots vectorizados 2..4 */
#define VIC_SLOT_ACTIVO   0x20u

#define PIN_EINT0  16u
#define PIN_EINT1  14u
#define PIN_EINT2  15u

static hal_ext_int_cb_t s_callback = 0;

/* Linea EINT (0..2) del pin, o EINT_NINGUNA */
static uint32_t eint_de_pin(HAL_GPIO_PIN_T pin){
	switch (pin){
		case PIN_EINT0: return 0u;
		case PIN_EINT1: return 1u;
		case PIN_EINT2: return 2u;
		default:        return EINT_NINGUNA;
	}
}

/* Parte comun de las RSI: deshabilitar la linea, intentar borrar el flag y avisar */
static void tratar_eint(uint32_t eint, uint32_t pin){
	VICIntEnClr = 1u << (VIC_FUENTE_EINT0 + eint);
	EXTINT = 1u << eint;              /* con el boton pulsado sigue a 1 (nivel) */
	if (s_callback != 0) s_callback(pin);
	VICVectAddr = 0;                  /* fin de la interrupcion en el VIC */
}

static void eint0_rsi(void) __irq { tratar_eint(0u, PIN_EINT0); }
static void eint1_rsi(void) __irq { tratar_eint(1u, PIN_EINT1); }
static void eint2_rsi(void) __irq { tratar_eint(2u, PIN_EINT2); }

void hal_ext_int_iniciar(hal_ext_int_cb_t f_callback){
	s_callback = f_callback;
	VICIntEnClr = 7u << VIC_FUENTE_EINT0;      /* las tres deshabilitadas */
}

bool hal_ext_int_config_pin(HAL_GPIO_PIN_T pin){
	uint32_t eint = eint_de_pin(pin);

	if (eint == EINT_NINGUNA) return false;

	VICIntEnClr = 1u << (VIC_FUENTE_EINT0 + eint);

	/* Conectar el pin a su EINT (PINSEL, capitulo 7) */
	switch (pin){
		case PIN_EINT0: PINSEL1 = (PINSEL1 & ~(3u << 0))  | (1u << 0);  break;  /* 01 = EINT0 */
		case PIN_EINT1: PINSEL0 = (PINSEL0 & ~(3u << 28)) | (2u << 28); break;  /* 10 = EINT1 */
		default:        PINSEL0 = (PINSEL0 & ~(3u << 30)) | (2u << 30); break;  /* 10 = EINT2 */
	}

	/* Vector de la RSI */
	switch (eint){
		case 0u:
			VICVectAddr2 = (unsigned long)eint0_rsi;
			VICVectCntl2 = VIC_SLOT_ACTIVO | (VIC_FUENTE_EINT0 + 0u);
			break;
		case 1u:
			VICVectAddr3 = (unsigned long)eint1_rsi;
			VICVectCntl3 = VIC_SLOT_ACTIVO | (VIC_FUENTE_EINT0 + 1u);
			break;
		default:
			VICVectAddr4 = (unsigned long)eint2_rsi;
			VICVectCntl4 = VIC_SLOT_ACTIVO | (VIC_FUENTE_EINT0 + 2u);
			break;
	}

	EXTINT = 1u << eint;          /* el manual pide borrar el flag al configurar */
	return true;
}

void hal_ext_int_habilitar(HAL_GPIO_PIN_T pin){
	uint32_t eint = eint_de_pin(pin);
	if (eint == EINT_NINGUNA) return;
	EXTINT = 1u << eint;                               /* borrar pendiente */
	VICIntEnable = 1u << (VIC_FUENTE_EINT0 + eint);
}

void hal_ext_int_deshabilitar(HAL_GPIO_PIN_T pin){
	uint32_t eint = eint_de_pin(pin);
	if (eint == EINT_NINGUNA) return;
	VICIntEnClr = 1u << (VIC_FUENTE_EINT0 + eint);
}

bool hal_ext_int_activa(HAL_GPIO_PIN_T pin){
	uint32_t eint = eint_de_pin(pin);
	if (eint == EINT_NINGUNA) return false;
	EXTINT = 1u << eint;                       /* solo se borra si el pin ya esta a 1 */
	return (EXTINT & (1u << eint)) != 0;
}

void hal_ext_int_habilitar_despertar(HAL_GPIO_PIN_T pin){
	uint32_t eint = eint_de_pin(pin);
	if (eint == EINT_NINGUNA) return;
	EXTWAKE |= 1u << eint;
}

void hal_ext_int_deshabilitar_despertar(HAL_GPIO_PIN_T pin){
	uint32_t eint = eint_de_pin(pin);
	if (eint == EINT_NINGUNA) return;
	EXTWAKE &= ~(1u << eint);
}
