#ifndef HARDWARE_H
#define HARDWARE_H

#include "driver/gpio.h"
#include "driver/adc.h"


#define PIN_DHT22      GPIO_NUM_4
#define CANAL_MQ135    ADC1_CHANNEL_6     /* GPIO34 (ADC1: compatible con WiFi) */
#define PIN_LLAMA      GPIO_NUM_27        /* salida digital DO del sensor de llama */
#define PIN_BUZZER     GPIO_NUM_25
#define PIN_LED_R      GPIO_NUM_16
#define PIN_LED_G      GPIO_NUM_17
#define PIN_LED_B      GPIO_NUM_18
#define PIN_BOTON      GPIO_NUM_0         /* botón BOOT: pulsado al arrancar = modo configuración */

#endif
