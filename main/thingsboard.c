#include "thingsboard.h"
#include <stdio.h>
#include <string.h>
#include "esp_system.h"
#include "esp_event.h"
#include "esp_ota_ops.h"
#include "mqtt_client.h"
#include "cJSON.h"
#include "configuracion.h"
#include "parametros.h"
#include "wifi.h"
#include "ota.h"
#include "avisos.h"

#define TOPIC_TELEMETRIA    "v1/devices/me/telemetry"
#define TOPIC_ATRIBUTOS     "v1/devices/me/attributes"
#define TOPIC_ATR_PEDIR     "v1/devices/me/attributes/request/1"
#define TOPIC_ATR_RESP      "v1/devices/me/attributes/response/+"
#define TOPIC_RPC_PETICION  "v1/devices/me/rpc/request/+"
#define PREFIJO_RPC         "v1/devices/me/rpc/request/"
#define PREFIJO_RPC_RESP    "v1/devices/me/rpc/response/"

static esp_mqtt_client_handle_t mqtt = NULL;
static volatile bool mqtt_ok = false;
static int baseline_mq135 = 0;

static void publicar(const char *topic, const char *json)
{
    if (mqtt_ok) esp_mqtt_client_publish(mqtt, topic, json, 0, 1, 0);
}

static void publicar_atributos(void)
{
    const esp_partition_t *p = esp_ota_get_running_partition();
    char json[520];
    snprintf(json, sizeof(json),
             "{\"ip\":\"%s\",\"particion\":\"%s\",\"compilado\":\"%s %s\",\"nombre\":\"%s\","
             "\"regla30_temp\":%.1f,\"regla30_hum\":%.1f,"
             "\"angstrom_peligro\":%.1f,\"angstrom_seguro\":%.1f,"
             "\"factor_humo\":%.2f,\"baseline\":%d,\"umbral_humo\":%d,"
             "\"muestreo_seguro_ms\":%d,\"envio_seguro_s\":%d}",
             wifi_ip(), p ? p->label : "-", __DATE__, __TIME__, config_obtener()->nombre,
             config_obtener()->regla30_temp, config_obtener()->regla30_hum, ANGSTROM_PELIGRO, ANGSTROM_SEGURO,
             config_obtener()->factor_humo, baseline_mq135, (int)(baseline_mq135 * config_obtener()->factor_humo),
             config_obtener()->muestreo_seguro_ms, config_obtener()->envio_seguro_s);
    publicar(TOPIC_ATRIBUTOS, json);
}

static void procesar_rpc(const char *id, cJSON *raiz)
{
    cJSON *metodo = cJSON_GetObjectItem(raiz, "method");
    cJSON *params = cJSON_GetObjectItem(raiz, "params");
    if (!cJSON_IsString(metodo)) return;
    printf("RPC recibido: %s\n", metodo->valuestring);

    char respuesta[160];
    bool reiniciar = false;
    if (strcmp(metodo->valuestring, "actualizarOTA") == 0) {
        cJSON *url = cJSON_IsObject(params) ? cJSON_GetObjectItem(params, "url") : NULL;
        const char *msg = iniciar_ota(cJSON_IsString(url) ? url->valuestring : NULL);
        snprintf(respuesta, sizeof(respuesta), "{\"resultado\":\"%s\"}", msg);
    } else if (strcmp(metodo->valuestring, "reiniciar") == 0) {
        snprintf(respuesta, sizeof(respuesta), "{\"resultado\":\"Reiniciando\"}");
        reiniciar = true;
    } else if (strcmp(metodo->valuestring, "modoConfiguracion") == 0) {
        pedir_modo_config(true);
        snprintf(respuesta, sizeof(respuesta), "{\"resultado\":\"Reiniciando en modo configuracion BLE\"}");
        reiniciar = true;
    } else {
        snprintf(respuesta, sizeof(respuesta), "{\"error\":\"Metodo desconocido\"}");
    }

    char topic[80];
    snprintf(topic, sizeof(topic), PREFIJO_RPC_RESP "%s", id);
    publicar(topic, respuesta);

    if (reiniciar) {
        vTaskDelay(pdMS_TO_TICKS(1000));
        esp_restart();
    }
}

static void evento_mqtt(void *arg, esp_event_base_t base, int32_t id, void *datos)
{
    esp_mqtt_event_handle_t ev = (esp_mqtt_event_handle_t)datos;

    switch ((esp_mqtt_event_id_t)id) {
    case MQTT_EVENT_CONNECTED:
        printf("Conectado a ThingsBoard\n");
        mqtt_ok = true;
        esp_mqtt_client_subscribe(mqtt, TOPIC_RPC_PETICION, 1);
        esp_mqtt_client_subscribe(mqtt, TOPIC_ATRIBUTOS, 1);
        esp_mqtt_client_subscribe(mqtt, TOPIC_ATR_RESP, 1);
        publicar(TOPIC_ATR_PEDIR, "{\"sharedKeys\":\"fw_title,fw_version,ota_url\"}");
        publicar(TOPIC_TELEMETRIA, "{\"current_fw_title\":\"" FW_TITLE "\","
                                   "\"current_fw_version\":\"" FW_VERSION "\"}");
        publicar_atributos();
        comprobar_ota_terminada();
        esp_ota_mark_app_valid_cancel_rollback();
        break;

    case MQTT_EVENT_DISCONNECTED:
        if (mqtt_ok) {
            printf("Desconectado de ThingsBoard: el servidor ha cerrado la sesion tras conectar.\n");
        } else {
            printf("Desconectado de ThingsBoard (no se llego a conectar)\n");
        }
        mqtt_ok = false;
        break;

    case MQTT_EVENT_ERROR:
        if (ev->error_handle->error_type == MQTT_ERROR_TYPE_CONNECTION_REFUSED) {
            int codigo = ev->error_handle->connect_return_code;
            printf("ThingsBoard RECHAZA la conexion (codigo %d)%s\n", codigo,
                   (codigo == MQTT_CONNECTION_REFUSE_BAD_USERNAME ||
                    codigo == MQTT_CONNECTION_REFUSE_NOT_AUTHORIZED) ? ": TOKEN incorrecto" : "");
        } else if (ev->error_handle->error_type == MQTT_ERROR_TYPE_TCP_TRANSPORT) {
            int err_sock = ev->error_handle->esp_transport_sock_errno;
            printf("Error de conexion con %s: errno=%d (%s)\n",
                   config_obtener()->tb_mqtt_uri, err_sock, strerror(err_sock));
        }
        break;

    case MQTT_EVENT_DATA: {
        if (ev->data_len != ev->total_data_len || ev->topic_len >= 128) break;
        char topic[128];
        memcpy(topic, ev->topic, ev->topic_len);
        topic[ev->topic_len] = '\0';

        cJSON *raiz = cJSON_ParseWithLength(ev->data, ev->data_len);
        if (!raiz) break;
        if (strncmp(topic, PREFIJO_RPC, strlen(PREFIJO_RPC)) == 0) {
            procesar_rpc(topic + strlen(PREFIJO_RPC), raiz);
        } else if (strncmp(topic, TOPIC_ATRIBUTOS, strlen(TOPIC_ATRIBUTOS)) == 0) {
            procesar_atributos(raiz);
        }
        cJSON_Delete(raiz);
        break;
    }
    default:
        break;
    }
}

void iniciar_mqtt(void)
{
    esp_mqtt_client_config_t c = {
        .broker.address.uri = config_obtener()->tb_mqtt_uri,
        .credentials.username = config_obtener()->tb_token,
        .session.keepalive = 60,              /* menos tráfico = más tiempo dormido */
    };
    mqtt = esp_mqtt_client_init(&c);
    esp_mqtt_client_register_event(mqtt, ESP_EVENT_ANY_ID, evento_mqtt, NULL);
    esp_mqtt_client_start(mqtt);
}

bool thingsboard_conectado(void)
{
    return mqtt_ok;
}

void thingsboard_publicar_json(const char *json)
{
    publicar(TOPIC_TELEMETRIA, json);
}

void thingsboard_fijar_baseline(int baseline)
{
    baseline_mq135 = baseline;
    publicar_atributos();
}

bool thingsboard_procesar_ciclo(int64_t ahora, const lectura_t *lectura,
                                const evaluacion_t *riesgo, int baseline,
                                const politica_energia_t *politica)
{
    static int64_t ultimo_envio = -1000000000LL;
    static nivel_t nivel_anterior = SEGURO;

    /* El aviso viaja con la telemetría; si no hay conexión se
     * reintenta en el siguiente ciclo hasta que salga. */
    bool aviso = hay_que_avisar(riesgo->nivel);
    bool enviar = aviso || (riesgo->nivel != nivel_anterior) ||
                  (ahora - ultimo_envio >= (int64_t)politica->envio_s * 1000000);
    if (enviar && mqtt_ok) {
        char json[700];
        snprintf(json, sizeof(json),
                 "{\"temperatura\":%.1f,\"humedad\":%.1f,\"t_norm\":%.3f,\"h_norm\":%.3f,"
                 "\"angstrom\":%.2f,\"regla30\":%d,"
                 "\"gas\":%d,\"gas_norm\":%.3f,\"baseline\":%d,\"umbral_humo\":%d,"
                 "\"llama\":%d,\"s_clima\":%d,\"s_humo\":%d,\"s_llama\":%d,"
                 "\"confianza\":%.2f,\"nivel\":%d,\"estado\":\"%s\","
                 "\"dht_ok\":%d,\"rssi\":%d,"
                 "\"modo_energia\":\"%s\",\"muestreo_ms\":%d,\"envio_s\":%d,"
                 "\"heap_libre\":%u%s}",
                 lectura->temperatura, lectura->humedad, riesgo->t_norm, riesgo->h_norm,
                 riesgo->I, riesgo->regla_30 ? 1 : 0,
                 lectura->gas, riesgo->gas_norm, baseline, (int)(baseline * config_obtener()->factor_humo),
                 riesgo->s_llama, riesgo->s_clima, riesgo->s_humo, riesgo->s_llama,
                 riesgo->C, (int)riesgo->nivel, nombre_nivel(riesgo->nivel),
                 lectura->dht_ok ? 1 : 0, leer_rssi(),
                 politica->alerta ? "ALERTA" : "AHORRO", politica->muestreo_ms, politica->envio_s,
                 (unsigned)esp_get_free_heap_size(), aviso ? ",\"aviso\":1" : "");
        publicar(TOPIC_TELEMETRIA, json);
        ultimo_envio = ahora;
        if (aviso) aviso_enviado(riesgo->nivel);
    }
    nivel_anterior = riesgo->nivel;
    return enviar;
}
