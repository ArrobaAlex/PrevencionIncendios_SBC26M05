#ifndef AVISOS_H
#define AVISOS_H

#include <stdbool.h>
#include "riesgo.h"

bool hay_que_avisar(nivel_t nivel);
void aviso_enviado(nivel_t nivel);

#endif
