#ifndef ACTUADORES_H
#define ACTUADORES_H

#include "riesgo.h"

void actuadores_iniciar(void);
void led(int r, int g, int b);
void actualizar_actuadores(nivel_t n);
void actuadores_destello_seguro(void);

#endif
