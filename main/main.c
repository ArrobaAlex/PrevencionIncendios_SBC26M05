#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"
#include "hardware.h"
#include "parametros.h"
#include "configuracion.h"
#include "sensores.h"
#include "riesgo.h"
#include "actuadores.h"
#include "bluetooth.h"
#include "energia.h"
#include "wifi.h"
#include "thingsboard.h"

static void monitor_serie(const lectura_t *lectura, const evaluacion_t *riesgo,
                          int baseline, const politica_energia_t *politica, bool enviar)
{
    const char *riesgo_I = (riesgo->I < ANGSTROM_PELIGRO) ? "muy favorable a incendio"
                         : (riesgo->I > ANGSTROM_SEGURO)  ? "incendio improbable"
                         : "riesgo intermedio";
    printf("T=%.1f C (%.2f)  HR=%.1f %% (%.2f)  I=%.2f [%s]%s\n",
           lectura->temperatura, riesgo->t_norm, lectura->humedad, riesgo->h_norm, riesgo->I, riesgo_I,
           riesgo->regla_30 ? "  [regla 30]" : "");
    printf("Gas=%d (base %d, %.2f)  Llama=%s\n", lectura->gas, baseline, riesgo->gas_norm, lectura->llama ? "SI" : "no");
    printf("Sclima=%d Shumo=%d Sllama=%d  C=%.2f  ->  %s  [%s, %s]\n\n",
           riesgo->s_clima, riesgo->s_humo, riesgo->s_llama, riesgo->C, nombre_nivel(riesgo->nivel),
           politica->alerta ? "ALERTA" : "AHORRO",
           enviar && thingsboard_conectado() ? "enviado" : (thingsboard_conectado() ? "sin envio" : "sin conexion"));
}

void app_main(void)
{
    printf("%s v%s\n", FW_TITLE, FW_VERSION);
    TaskHandle_t tarea = xTaskGetCurrentTaskHandle();

    iniciar_nvs();
    config_cargar();
    sensores_iniciar_gpio(tarea);

    /* Botón BOOT para entrar en modo configuración */
    gpio_reset_pin(PIN_BOTON);
    gpio_set_direction(PIN_BOTON, GPIO_MODE_INPUT);
    gpio_set_pull_mode(PIN_BOTON, GPIO_PULLUP_ONLY);

    actuadores_iniciar();
    sensores_iniciar_adc();

    printf("Pulsa BOOT en los proximos 3 s para entrar en modo configuracion Bluetooth...\n");
    bool boton = false;
    for (int i = 0; i < 60 && !boton; i++) {
        led((i / 5) % 2, (i / 5) % 2, (i / 5) % 2);   /* parpadeo blanco */
        vTaskDelay(pdMS_TO_TICKS(50));
        boton = gpio_get_level(PIN_BOTON) == 0;
    }
    led(0, 0, 0);
    if (boton || !config_completa() || modo_config_pedido()) {
        if (!config_completa()) printf("Config incompleta: falta wifi_ssid o tb_token\n");
        modo_configuracion_ble();          /* con Bluetooth no vuelve: termina reiniciando */
    }

    bluetooth_liberar_memoria();
    configurar_ahorro_energia();
    iniciar_wifi();
    iniciar_mqtt();

    int baseline = calibrar_mq135();
    thingsboard_fijar_baseline(baseline);
    const config_t *cfg = config_obtener();

    while (1) {
        int64_t ahora = esp_timer_get_time();

        /* 1. Lectura de sensores. */
        lectura_t lectura = sensores_leer(ahora);

        /* 2 y 3. Normalización y validación cruzada. */
        evaluacion_t riesgo = evaluar_riesgo(lectura.temperatura, lectura.humedad,
                                             lectura.gas, lectura.llama, baseline,
                                             cfg->regla30_temp, cfg->regla30_hum,
                                             cfg->factor_humo);

        /* 4. Actuadores. */
        actualizar_actuadores(riesgo.nivel);

        /* 5. Consumo adaptativo, telemetría y avisos. */
        politica_energia_t politica = energia_politica(riesgo.nivel);
        modo_wifi(politica.alerta);
        bool enviar = thingsboard_procesar_ciclo(ahora, &lectura, &riesgo, baseline, &politica);
        monitor_serie(&lectura, &riesgo, baseline, &politica, enviar);

        /* Espera interrumpible por el sensor de llama. */
        if (riesgo.nivel == SEGURO) actuadores_destello_seguro();
        sensores_rearmar_llama(lectura.llama);
        ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(politica.muestreo_ms));
    }
}
