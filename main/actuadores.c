#include "actuadores.h"
#include "hardware.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

void led(int r, int g, int b)
{
    gpio_set_level(PIN_LED_R, r);
    gpio_set_level(PIN_LED_G, g);
    gpio_set_level(PIN_LED_B, b);
}

void actualizar_actuadores(nivel_t n)
{
    switch (n) {
    case SEGURO:           led(0, 0, 0); gpio_set_level(PIN_BUZZER, 0); break;  /* destello verde */
    case PRE_ALERTA:       led(1, 1, 0); gpio_set_level(PIN_BUZZER, 0); break;  /* amarillo */
    case SOSPECHA:         led(0, 0, 1); gpio_set_level(PIN_BUZZER, 0); break;  /* azul */
    case FUEGO_CONFIRMADO: led(1, 0, 0); gpio_set_level(PIN_BUZZER, 1); break;  /* rojo + zumbador */
    }
}

void actuadores_iniciar(void)
{
    /* Salidas: LED RGB y zumbador */
    gpio_num_t salidas[] = { PIN_LED_R, PIN_LED_G, PIN_LED_B, PIN_BUZZER };
    for (int i = 0; i < 4; i++) {
        gpio_reset_pin(salidas[i]);
        gpio_set_direction(salidas[i], GPIO_MODE_OUTPUT);
        gpio_set_level(salidas[i], 0);
    }
}

void actuadores_destello_seguro(void)
{
    led(0, 1, 0);
    vTaskDelay(pdMS_TO_TICKS(60));
    led(0, 0, 0);
}
