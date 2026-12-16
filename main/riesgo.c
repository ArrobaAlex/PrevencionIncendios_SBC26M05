#include "riesgo.h"
#include "parametros.h"


static float limitar(float x, float min, float max)
{
    if (x < min) return min;
    if (x > max) return max;
    return x;
}

static float normalizar_temperatura(float t)
{
    return (limitar(t, -40, 80) + 40) / 120.0;
}

static float normalizar_humedad(float h)
{
    return limitar(h, 0, 100) / 100.0;
}

static float normalizar_gas(int lectura, int baseline)
{
    return limitar((float)(lectura - baseline) / (4095 - baseline), 0, 1);
}

static float indice_angstrom(float t, float h)
{
    return h / 20.0 + (27.0 - t) / 10.0;
}

static nivel_t calcular_nivel(float c)
{
    if (c >= 0.59) return FUEGO_CONFIRMADO; 
    if (c >= 0.39) return SOSPECHA;
    if (c >= 0.19) return PRE_ALERTA;
    return SEGURO;
}

const char *nombre_nivel(nivel_t n)
{
    switch (n) {
    case SEGURO:           return "SEGURO";
    case PRE_ALERTA:       return "PRE-ALERTA: clima seco y caluroso";
    case SOSPECHA:         return "SOSPECHA: aviso de precaucion";
    case FUEGO_CONFIRMADO: return "FUEGO CONFIRMADO: alerta critica";
    }
    return "";
}

evaluacion_t evaluar_riesgo(float temperatura, float humedad, int gas, bool llama,
                           int baseline, float regla30_temp, float regla30_hum,
                           float factor_humo)
{
    float t_norm = normalizar_temperatura(temperatura);
    float h_norm = normalizar_humedad(humedad);
    float gas_norm = normalizar_gas(gas, baseline);
    float I = indice_angstrom(temperatura, humedad);

    /* ---------- 3. Validación cruzada ---------- */
    bool regla_30 = (temperatura > regla30_temp) && (humedad < regla30_hum);
    int s_clima = (I < ANGSTROM_PELIGRO || regla_30) ? 1 : 0;
    int s_humo  = (gas > baseline * factor_humo) ? 1 : 0;
    int s_llama = llama ? 1 : 0;

    float C = 0.20 * s_clima + 0.40 * s_humo + 0.40 * s_llama;
    nivel_t nivel = calcular_nivel(C);

    return (evaluacion_t) {
        .t_norm = t_norm, .h_norm = h_norm, .gas_norm = gas_norm, .I = I,
        .regla_30 = regla_30, .s_clima = s_clima, .s_humo = s_humo,
        .s_llama = s_llama, .C = C, .nivel = nivel,
    };
}
