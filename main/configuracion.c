#include "configuracion.h"
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "nvs_flash.h"
#include "nvs.h"
#include "config.h"

static config_t cfg;

typedef enum { TEXTO, REAL, ENTERO } tipo_campo_t;
typedef struct {
    const char *clave;
    tipo_campo_t tipo;
    void *valor;
    size_t max;
    bool secreto;      /* no se muestra por Bluetooth */
} campo_t;

static const campo_t CAMPOS[] = {
    { "nombre",             TEXTO,  cfg.nombre,              sizeof(cfg.nombre),      false },
    { "wifi_ssid",          TEXTO,  cfg.wifi_ssid,           sizeof(cfg.wifi_ssid),   false },
    { "wifi_pass",          TEXTO,  cfg.wifi_pass,           sizeof(cfg.wifi_pass),   true  },
    { "tb_mqtt_uri",        TEXTO,  cfg.tb_mqtt_uri,         sizeof(cfg.tb_mqtt_uri), false },
    { "tb_http_url",        TEXTO,  cfg.tb_http_url,         sizeof(cfg.tb_http_url), false },
    { "tb_token",           TEXTO,  cfg.tb_token,            sizeof(cfg.tb_token),    true  },
    { "regla30_temp",       REAL,   &cfg.regla30_temp,       0, false },
    { "regla30_hum",        REAL,   &cfg.regla30_hum,        0, false },
    { "factor_humo",        REAL,   &cfg.factor_humo,        0, false },
    { "muestreo_seguro_ms", ENTERO, &cfg.muestreo_seguro_ms, 0, false },
    { "envio_seguro_s",     ENTERO, &cfg.envio_seguro_s,     0, false },
};
#define NUM_CAMPOS (sizeof(CAMPOS) / sizeof(CAMPOS[0]))

static void config_por_defecto(void)
{
    memset(&cfg, 0, sizeof(cfg));
    snprintf(cfg.nombre, sizeof(cfg.nombre), "%s", CFG_NOMBRE);
    snprintf(cfg.wifi_ssid, sizeof(cfg.wifi_ssid), "%s", CFG_WIFI_SSID);
    snprintf(cfg.wifi_pass, sizeof(cfg.wifi_pass), "%s", CFG_WIFI_PASS);
    snprintf(cfg.tb_mqtt_uri, sizeof(cfg.tb_mqtt_uri), "%s", CFG_TB_MQTT_URI);
    snprintf(cfg.tb_http_url, sizeof(cfg.tb_http_url), "%s", CFG_TB_HTTP_URL);
    snprintf(cfg.tb_token, sizeof(cfg.tb_token), "%s", CFG_TB_TOKEN);
    cfg.regla30_temp = CFG_REGLA30_TEMP;
    cfg.regla30_hum = CFG_REGLA30_HUM;
    cfg.factor_humo = CFG_FACTOR_HUMO;
    cfg.muestreo_seguro_ms = CFG_MUESTREO_SEGURO_MS;
    cfg.envio_seguro_s = CFG_ENVIO_SEGURO_S;
}

static const campo_t *buscar_campo(const char *clave)
{
    for (int i = 0; i < NUM_CAMPOS; i++) {
        if (strcmp(CAMPOS[i].clave, clave) == 0) return &CAMPOS[i];
    }
    return NULL;
}

/* Cambia un parámetro a partir de su texto. Devuelve false si la clave no existe. */
static bool config_poner(const char *clave, const char *valor)
{
    const campo_t *c = buscar_campo(clave);
    if (!c) return false;
    if (c->tipo == TEXTO) {
        strncpy((char *)c->valor, valor, c->max - 1);
        ((char *)c->valor)[c->max - 1] = '\0';
    } else if (c->tipo == REAL) {
        *(float *)c->valor = strtof(valor, NULL);
    } else {
        *(int *)c->valor = atoi(valor);
    }
    return true;
}

/* Texto de un elemento JSON (cadena o número) */
bool texto_json(cJSON *item, char *txt, size_t max)
{
    if (cJSON_IsString(item)) {
        snprintf(txt, max, "%s", item->valuestring);
    } else if (cJSON_IsNumber(item)) {
        snprintf(txt, max, "%.10g", item->valuedouble);
    } else {
        return false;
    }
    return true;
}

/* Configuración en JSON (hay que liberar el resultado con free) */
char *config_a_json(bool ocultar_secretos)
{
    cJSON *obj = cJSON_CreateObject();
    for (int i = 0; i < NUM_CAMPOS; i++) {
        const campo_t *c = &CAMPOS[i];
        if (c->tipo == TEXTO) {
            const char *v = (const char *)c->valor;
            cJSON_AddStringToObject(obj, c->clave,
                                    (ocultar_secretos && c->secreto) ? (v[0] ? "****" : "") : v);
        } else if (c->tipo == REAL) {
            cJSON_AddNumberToObject(obj, c->clave, *(float *)c->valor);
        } else {
            cJSON_AddNumberToObject(obj, c->clave, *(int *)c->valor);
        }
    }
    char *txt = cJSON_PrintUnformatted(obj);
    cJSON_Delete(obj);
    return txt;
}

/* ---- Cambios hechos por Bluetooth (se guardan en la NVS) ---- */

static cJSON *leer_cambios_ble(void)
{
    nvs_handle_t h;
    char buf[700];
    size_t len = sizeof(buf);
    cJSON *obj = NULL;
    if (nvs_open("config", NVS_READONLY, &h) == ESP_OK) {
        if (nvs_get_str(h, "cambios", buf, &len) == ESP_OK) obj = cJSON_Parse(buf);
        nvs_close(h);
    }
    return obj ? obj : cJSON_CreateObject();
}

static bool guardar_cambios_ble(cJSON *cambios)
{
    nvs_handle_t h;
    char *txt = cJSON_PrintUnformatted(cambios);
    bool ok = false;
    if (txt && nvs_open("config", NVS_READWRITE, &h) == ESP_OK) {
        ok = nvs_set_str(h, "cambios", txt) == ESP_OK && nvs_commit(h) == ESP_OK;
        nvs_close(h);
    }
    free(txt);
    return ok;
}

/* Aplica un cambio recibido por Bluetooth y lo guarda en la NVS */
bool config_cambiar_ble(const char *clave, const char *valor)
{
    if (!config_poner(clave, valor)) return false;
    cJSON *cambios = leer_cambios_ble();
    cJSON_DeleteItemFromObject(cambios, clave);
    cJSON_AddStringToObject(cambios, clave, valor);
    bool ok = guardar_cambios_ble(cambios);
    cJSON_Delete(cambios);
    return ok;
}

/* Borra los cambios del Bluetooth: se vuelve a los valores de config.h */
void config_borrar_cambios_ble(void)
{
    nvs_handle_t h;
    if (nvs_open("config", NVS_READWRITE, &h) == ESP_OK) {
        nvs_erase_key(h, "cambios");
        nvs_commit(h);
        nvs_close(h);
    }
    config_por_defecto();
}

/* Valores de config.h + cambios hechos por Bluetooth */
void config_cargar(void)
{
    config_por_defecto();
    cJSON *cambios = leer_cambios_ble();
    cJSON *item;
    int n = 0;
    cJSON_ArrayForEach(item, cambios) {
        char txt[130];
        if (!texto_json(item, txt, sizeof(txt))) continue;
        const campo_t *c = buscar_campo(item->string);
        if (c && config_poner(item->string, txt)) {
            printf("Config: '%s' cambiado por Bluetooth = %s\n", item->string, c->secreto ? "****" : txt);
            n++;
        }
    }
    cJSON_Delete(cambios);
    printf("Config: valores de config.h%s (WiFi '%s', nodo '%s')\n",
           n ? " + cambios por Bluetooth" : "", cfg.wifi_ssid, cfg.nombre);
}

bool config_completa(void)
{
    return cfg.wifi_ssid[0] && cfg.tb_token[0];
}

/* Bandera en NVS para entrar en modo configuración en el próximo arranque */
void pedir_modo_config(bool activar)
{
    nvs_handle_t h;
    if (nvs_open("sistema", NVS_READWRITE, &h) != ESP_OK) return;
    nvs_set_u8(h, "modo_config", activar ? 1 : 0);
    nvs_commit(h);
    nvs_close(h);
}

bool modo_config_pedido(void)
{
    nvs_handle_t h;
    uint8_t v = 0;
    if (nvs_open("sistema", NVS_READONLY, &h) != ESP_OK) return false;
    nvs_get_u8(h, "modo_config", &v);
    nvs_close(h);
    return v == 1;
}

void iniciar_nvs(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        nvs_flash_erase();
        nvs_flash_init();
    }
}

const config_t *config_obtener(void)
{
    return &cfg;
}
