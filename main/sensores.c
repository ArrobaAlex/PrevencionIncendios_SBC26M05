#include "sensores.h"
#include <stdio.h>
#include "esp_timer.h"
#include "esp_rom_sys.h"
#include "hardware.h"
#include "parametros.h"
#include "energia.h"
#include "actuadores.h"
#include "configuracion.h"

static TaskHandle_t tarea_principal = NULL;


static portMUX_TYPE mux_dht = portMUX_INITIALIZER_UNLOCKED;

static int esperar(int nivel, int max_us)
{
    int64_t inicio = esp_timer_get_time();
    while (gpio_get_level(PIN_DHT22) == nivel) {
        if (esp_timer_get_time() - inicio > max_us) return -1;
    }
    return (int)(esp_timer_get_time() - inicio);
}

static bool leer_bits_dht22(uint8_t d[5])
{
    if (esperar(1, 100) < 0 || esperar(0, 100) < 0 || esperar(1, 100) < 0) {
        return false;
    }
    for (int i = 0; i < 40; i++) {
        if (esperar(0, 80) < 0) return false;
        int alto = esperar(1, 100);
        if (alto < 0) return false;
        d[i / 8] <<= 1;
        if (alto > 45) d[i / 8] |= 1;
    }
    return true;
}

static bool leer_dht22(float *temperatura, float *humedad)
{
    uint8_t d[5] = {0};

    /* Durante la lectura: CPU a máxima frecuencia y sin light sleep */
    energia_bloquear_cpu();

    gpio_set_direction(PIN_DHT22, GPIO_MODE_OUTPUT);
    gpio_set_level(PIN_DHT22, 0);
    esp_rom_delay_us(2000);
    gpio_set_level(PIN_DHT22, 1);
    esp_rom_delay_us(30);
    gpio_set_direction(PIN_DHT22, GPIO_MODE_INPUT);

    portENTER_CRITICAL(&mux_dht);
    bool ok = leer_bits_dht22(d);
    portEXIT_CRITICAL(&mux_dht);

    energia_liberar_cpu();
    if (!ok) return false;

    if (((d[0] + d[1] + d[2] + d[3]) & 0xFF) != d[4]) return false;

    *humedad = ((d[0] << 8) | d[1]) / 10.0;
    *temperatura = (((d[2] & 0x7F) << 8) | d[3]) / 10.0;
    if (d[2] & 0x80) *temperatura = -*temperatura;
    return true;
}


static int leer_mq135(void)
{
    int suma = 0;
    for (int i = 0; i < 16; i++) {
        suma += adc1_get_raw(CANAL_MQ135);
    }
    return suma / 16;
}


static bool leer_llama(void)
{
    return gpio_get_level(PIN_LLAMA) == 0;
}


static void isr_llama(void *arg)
{
    gpio_intr_disable(PIN_LLAMA);
    BaseType_t despertar = pdFALSE;
    if (tarea_principal) vTaskNotifyGiveFromISR(tarea_principal, &despertar);
    portYIELD_FROM_ISR(despertar);
}

void sensores_iniciar_gpio(TaskHandle_t tarea)
{
    tarea_principal = tarea;

    gpio_reset_pin(PIN_DHT22);
    gpio_set_pull_mode(PIN_DHT22, GPIO_PULLUP_ONLY);

    gpio_reset_pin(PIN_LLAMA);
    gpio_set_direction(PIN_LLAMA, GPIO_MODE_INPUT);
    gpio_set_intr_type(PIN_LLAMA, GPIO_INTR_LOW_LEVEL);
    gpio_install_isr_service(0);
    gpio_isr_handler_add(PIN_LLAMA, isr_llama, NULL);
}

void sensores_iniciar_adc(void)
{
    adc1_config_width(ADC_WIDTH_BIT_12);
    adc1_config_channel_atten(CANAL_MQ135, ADC_ATTEN_DB_12);
}

int calibrar_mq135(void)
{
    printf("Precalentando MQ-135 (%d s)...\n", PRECALENTAMIENTO_S);
    led(0, 0, 1);
    vTaskDelay(pdMS_TO_TICKS(PRECALENTAMIENTO_S * 1000));

    int suma = 0;
    for (int i = 0; i < MUESTRAS_BASELINE; i++) {
        suma += leer_mq135();
        vTaskDelay(pdMS_TO_TICKS(200));
    }
    int baseline = suma / MUESTRAS_BASELINE;
    if (baseline < 1) baseline = 1;
    printf("Baseline MQ-135 = %d  (umbral de humo = %d)\n\n",
           baseline, (int)(baseline * config_obtener()->factor_humo));
    led(0, 0, 0);
    return baseline;
}

lectura_t sensores_leer(int64_t ahora)
{
    static lectura_t lectura = { .temperatura = 20, .humedad = 50 };
    static int64_t ultimo_dht = -10000000;

    if (ahora - ultimo_dht >= 2000000) {
        lectura.dht_ok = leer_dht22(&lectura.temperatura, &lectura.humedad);
        ultimo_dht = ahora;
        if (!lectura.dht_ok) printf("Aviso: fallo leyendo el DHT-22, se usa la lectura anterior\n");
    }
    energia_bloquear_cpu();
    lectura.gas = leer_mq135();
    energia_liberar_cpu();
    lectura.llama = leer_llama();
    return lectura;
}

void sensores_rearmar_llama(bool llama)
{
    if (!llama) gpio_intr_enable(PIN_LLAMA);
}
