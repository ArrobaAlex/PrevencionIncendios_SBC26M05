#ifndef CONFIGURACION_H
#define CONFIGURACION_H

#include <stdbool.h>
#include <stddef.h>
#include "cJSON.h"

typedef struct {
    char  nombre[32];
    char  wifi_ssid[33];
    char  wifi_pass[65];
    char  tb_mqtt_uri[128];
    char  tb_http_url[128];
    char  tb_token[64];
    float regla30_temp;
    float regla30_hum;
    float factor_humo;
    int   muestreo_seguro_ms;
    int   envio_seguro_s;
} config_t;

const config_t *config_obtener(void);
void iniciar_nvs(void);
void config_cargar(void);
bool config_completa(void);
bool texto_json(cJSON *item, char *txt, size_t max);
char *config_a_json(bool ocultar_secretos);
bool config_cambiar_ble(const char *clave, const char *valor);
void config_borrar_cambios_ble(void);
void pedir_modo_config(bool activar);
bool modo_config_pedido(void);

#endif 
