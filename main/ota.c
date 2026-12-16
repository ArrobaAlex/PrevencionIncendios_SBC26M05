#include "ota.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_ota_ops.h"
#include "esp_https_ota.h"
#include "esp_http_client.h"
#include "esp_crt_bundle.h"
#include "nvs.h"
#include "configuracion.h"
#include "energia.h"
#include "thingsboard.h"

static volatile bool ota_en_curso = false;

static char fw_title_tb[64] = "";
static char fw_version_tb[32] = "";
static char ota_url_attr[256] = "";
static char url_ota[384] = "";

static void publicar_estado_ota(const char *estado, const char *error)
{
    char json[200];
    snprintf(json, sizeof(json), "{\"fw_state\":\"%s\",\"fw_error\":\"%s\"}", estado, error ? error : "");
    thingsboard_publicar_json(json);
    printf("OTA: %s %s\n", estado, error ? error : "");
}

static void publicar_progreso_ota(int porcentaje)
{
    char json[40];
    snprintf(json, sizeof(json), "{\"ota_progreso\":%d}", porcentaje);
    thingsboard_publicar_json(json);
}

void comprobar_ota_terminada(void)
{
    nvs_handle_t h;
    if (nvs_open("ota", NVS_READWRITE, &h) != ESP_OK) return;
    uint8_t pendiente = 0;
    nvs_get_u8(h, "pendiente", &pendiente);
    if (pendiente) {
        publicar_estado_ota("UPDATED", NULL);
        publicar_progreso_ota(100);
        nvs_set_u8(h, "pendiente", 0);
        nvs_commit(h);
    }
    nvs_close(h);
}

static void marcar_ota_pendiente(void)
{
    nvs_handle_t h;
    if (nvs_open("ota", NVS_READWRITE, &h) != ESP_OK) return;
    nvs_set_u8(h, "pendiente", 1);
    nvs_commit(h);
    nvs_close(h);
}

static void copiar_texto(cJSON *obj, const char *clave, char *destino, size_t max)
{
    cJSON *item = cJSON_GetObjectItem(obj, clave);
    if (cJSON_IsString(item)) {
        strncpy(destino, item->valuestring, max - 1);
        destino[max - 1] = '\0';
    }
}

void procesar_atributos(cJSON *raiz)
{
    cJSON *obj = cJSON_GetObjectItem(raiz, "shared");
    if (!obj) obj = raiz;

    copiar_texto(obj, "fw_title", fw_title_tb, sizeof(fw_title_tb));
    copiar_texto(obj, "fw_version", fw_version_tb, sizeof(fw_version_tb));
    copiar_texto(obj, "ota_url", ota_url_attr, sizeof(ota_url_attr));

    cJSON *borrados = cJSON_GetObjectItem(raiz, "deleted");
    cJSON *b;
    cJSON_ArrayForEach(b, borrados) {
        if (!cJSON_IsString(b)) continue;
        if (strcmp(b->valuestring, "ota_url") == 0) ota_url_attr[0] = '\0';
        if (strcmp(b->valuestring, "fw_title") == 0) fw_title_tb[0] = '\0';
        if (strcmp(b->valuestring, "fw_version") == 0) fw_version_tb[0] = '\0';
    }
}

static void codificar_url(const char *entrada, char *salida, size_t max)
{
    const char *hex = "0123456789ABCDEF";
    size_t j = 0;
    for (; *entrada && j + 4 < max; entrada++) {
        unsigned char c = (unsigned char)*entrada;
        if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
            salida[j++] = c;
        } else {
            salida[j++] = '%';
            salida[j++] = hex[c >> 4];
            salida[j++] = hex[c & 0x0F];
        }
    }
    salida[j] = '\0';
}

static void tarea_ota(void *arg)
{
    esp_http_client_config_t http = {
        .url = url_ota,
        .crt_bundle_attach = esp_crt_bundle_attach,
        .timeout_ms = 15000,
        .keep_alive_enable = true,
        .buffer_size_tx = 1024,
    };
    esp_https_ota_config_t ota_cfg = { .http_config = &http };
    esp_https_ota_handle_t ota = NULL;
    const char *error = NULL;

    /* Durante la OTA, CPU al máximo y sin light sleep: descarga más rápida */
    energia_bloquear_cpu();

    printf("OTA: descargando %s\n", url_ota);
    publicar_estado_ota("DOWNLOADING", NULL);
    publicar_progreso_ota(0);

    if (esp_https_ota_begin(&ota_cfg, &ota) != ESP_OK) {
        error = "No se pudo conectar con el servidor del firmware";
        goto fallo;
    }

    int total = esp_https_ota_get_image_size(ota);
    int ultimo = 0;
    esp_err_t err;
    while ((err = esp_https_ota_perform(ota)) == ESP_ERR_HTTPS_OTA_IN_PROGRESS) {
        if (total > 0) {
            int pct = (int)((int64_t)esp_https_ota_get_image_len_read(ota) * 100 / total);
            if (pct >= ultimo + 5) {
                ultimo = pct;
                publicar_progreso_ota(pct);
            }
        }
    }
    if (err != ESP_OK || !esp_https_ota_is_complete_data_received(ota)) {
        esp_https_ota_abort(ota);
        error = "Descarga interrumpida";
        goto fallo;
    }
    publicar_estado_ota("DOWNLOADED", NULL);

    err = esp_https_ota_finish(ota);
    if (err != ESP_OK) {
        error = (err == ESP_ERR_OTA_VALIDATE_FAILED) ? "Imagen de firmware no valida"
                                                     : "Error al escribir el firmware";
        goto fallo;
    }
    publicar_estado_ota("VERIFIED", NULL);
    publicar_progreso_ota(100);
    publicar_estado_ota("UPDATING", NULL);
    marcar_ota_pendiente();

    vTaskDelay(pdMS_TO_TICKS(2000));
    esp_restart();

fallo:
    publicar_estado_ota("FAILED", error);
    energia_liberar_cpu();
    ota_en_curso = false;
    vTaskDelete(NULL);
}

const char *iniciar_ota(const char *url_rpc)
{
    if (ota_en_curso) return "Ya hay una actualizacion en curso";

    if (url_rpc && url_rpc[0]) {
        strncpy(url_ota, url_rpc, sizeof(url_ota) - 1);
    } else if (ota_url_attr[0]) {
        strncpy(url_ota, ota_url_attr, sizeof(url_ota) - 1);
    } else if (fw_title_tb[0] && fw_version_tb[0]) {
        char titulo[100], version[60];
        codificar_url(fw_title_tb, titulo, sizeof(titulo));
        codificar_url(fw_version_tb, version, sizeof(version));
        snprintf(url_ota, sizeof(url_ota), "%s/api/v1/%s/firmware?title=%s&version=%s",
                 config_obtener()->tb_http_url, config_obtener()->tb_token, titulo, version);
    } else {
        publicar_estado_ota("FAILED", "No hay firmware asignado ni URL de OTA");
        return "No hay firmware asignado ni URL de OTA";
    }
    url_ota[sizeof(url_ota) - 1] = '\0';

    ota_en_curso = true;
    if (xTaskCreate(tarea_ota, "ota", 8192, NULL, 5, NULL) != pdPASS) {
        ota_en_curso = false;
        return "Sin memoria para la tarea OTA";
    }
    return "Actualizacion OTA iniciada";
}
