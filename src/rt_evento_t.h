/*****************
 * Cambiiado especto la anterior, Así el módulo de botones no depende de una constante escrita en otro sitio.
 * lo piden en la prac 4, las diapositivas piden dejar de repartir los IDs en una enumeracion global
 */
#ifndef RT_EVENTO_T_H
#define RT_EVENTO_T_H
 
#include <stdint.h>
 
typedef uint32_t EVENTO_T;
 
#define ev_VOID       0u                  // evento nulo
#define EVENTOS_MAX   12u                  // eventos reservables
#define EVENT_TYPES   (1u + EVENTOS_MAX)  //

#endif 
