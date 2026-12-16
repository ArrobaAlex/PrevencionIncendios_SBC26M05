#ifndef SENSORES_H
#define SENSORES_H

#include <stdbool.h>
#include <stdint.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

typedef struct {
    float temperatura;
    float humedad;
    bool dht_ok;
    int gas;
    bool llama;
} lectura_t;

void sensores_iniciar_gpio(TaskHandle_t tarea);
void sensores_iniciar_adc(void);
int calibrar_mq135(void);
/* El DHT-22 conserva su última lectura si falla o no han pasado 2 s. */
lectura_t sensores_leer(int64_t ahora);
void sensores_rearmar_llama(bool llama);

#endif 
