#ifndef RIESGO_H
#define RIESGO_H

#include <stdbool.h>

typedef enum {
    SEGURO,             /* C = 0.0  */
    PRE_ALERTA,         /* C = 0.2  solo clima seco y caluroso */
    SOSPECHA,           /* C = 0.4  solo humo o solo llama     */
    FUEGO_CONFIRMADO    /* C >= 0.6 dos o más sensores         */
} nivel_t;

typedef struct {
    float t_norm;
    float h_norm;
    float gas_norm;
    float I;
    bool regla_30;
    int s_clima;
    int s_humo;
    int s_llama;
    float C;
    nivel_t nivel;
} evaluacion_t;

evaluacion_t evaluar_riesgo(float temperatura, float humedad, int gas, bool llama,
                           int baseline, float regla30_temp, float regla30_hum,
                           float factor_humo);
const char *nombre_nivel(nivel_t n);

#endif 
