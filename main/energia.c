#include "energia.h"
#include <stdio.h>
#include "esp_pm.h"
#include "esp_sleep.h"
#include "hardware.h"
#include "parametros.h"
#include "configuracion.h"


static esp_pm_lock_handle_t lock_cpu = NULL;   

void configurar_ahorro_energia(void)
{
    esp_pm_config_t pm = {
        .max_freq_mhz = 160,
        .min_freq_mhz = 40,
        .light_sleep_enable = true,
    };
    esp_err_t err = esp_pm_configure(&pm);
    if (err != ESP_OK) {
        printf("Ahorro: no se pudo activar la gestion de energia (%s)\n", esp_err_to_name(err));
    } else {
        printf("Ahorro: DFS 40-160 MHz y light sleep automatico activados\n");
    }
    esp_pm_lock_create(ESP_PM_CPU_FREQ_MAX, 0, "lecturas", &lock_cpu);

    gpio_wakeup_enable(PIN_LLAMA, GPIO_INTR_LOW_LEVEL);
    esp_sleep_enable_gpio_wakeup();
}

void energia_bloquear_cpu(void)
{
    if (lock_cpu) esp_pm_lock_acquire(lock_cpu);
}

void energia_liberar_cpu(void)
{
    if (lock_cpu) esp_pm_lock_release(lock_cpu);
}

politica_energia_t energia_politica(nivel_t nivel)
{
    const config_t *cfg = config_obtener();
    politica_energia_t politica = {
        .alerta = nivel >= SOSPECHA,
        .muestreo_ms = (nivel == SEGURO) ? cfg->muestreo_seguro_ms : PERIODO_MS,
        .envio_s = (nivel == SEGURO) ? cfg->envio_seguro_s
                 : (nivel == PRE_ALERTA) ? ENVIO_PREALERTA_S : 0,
    };
    return politica;
}
