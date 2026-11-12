
#ifndef RT_GE_H
#define RT_GE_H
 
#include "rt_evento_t.h"
 
#define rt_GE_TIMEOUT_INACTIVIDAD_MS  20000u
 
// Funcion de la aplicacion que deja el sistema listo para dormir
typedef void (*rt_GE_f_antes_de_dormir_t)(void);
 
void rt_GE_iniciar(rt_GE_f_antes_de_dormir_t f_antes_de_dormir);
 
//declara ev como evento de usuario, cada vez que ocurra se reprograma la alarma de inactividad
void rt_GE_registrar_evento_usuario(EVENTO_T ev);
 
void rt_GE_lanzador(void);
 
#endif
