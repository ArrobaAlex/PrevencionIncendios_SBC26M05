#ifndef ENERGIA_H
#define ENERGIA_H

#include <stdbool.h>
#include "riesgo.h"

typedef struct {
    bool alerta;
    int muestreo_ms;
    int envio_s;
} politica_energia_t;

void configurar_ahorro_energia(void);
void energia_bloquear_cpu(void);
void energia_liberar_cpu(void);
politica_energia_t energia_politica(nivel_t nivel);

#endif 
