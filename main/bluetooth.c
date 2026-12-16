#include "bluetooth.h"
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"
#include "esp_system.h"
#include "sdkconfig.h"
#include "actuadores.h"
#include "configuracion.h"
#include "parametros.h"
#if CONFIG_BT_NIMBLE_ENABLED
#include "esp_bt.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "host/ble_hs.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"
#endif

#if CONFIG_BT_NIMBLE_ENABLED


static const ble_uuid128_t UUID_SERVICIO =
    BLE_UUID128_INIT(0x4b, 0x91, 0x31, 0xc3, 0xc9, 0xc5, 0xcc, 0x8f,
                     0x9e, 0x45, 0xb5, 0x1f, 0x01, 0x00, 0x41, 0xc1);
static const ble_uuid128_t UUID_CONFIG =
    BLE_UUID128_INIT(0x4b, 0x91, 0x31, 0xc3, 0xc9, 0xc5, 0xcc, 0x8f,
                     0x9e, 0x45, 0xb5, 0x1f, 0x02, 0x00, 0x41, 0xc1);

static uint8_t ble_tipo_dir;
static volatile int64_t ble_ultima_actividad = 0;
static volatile bool ble_reiniciar = false;
static char ble_ultimo_resultado[64] = "Listo";

static void ble_procesar_orden(char *txt)
{
    /* quitar saltos de línea y espacios del final */
    size_t n = strlen(txt);
    while (n && (txt[n - 1] == '\n' || txt[n - 1] == '\r' || txt[n - 1] == ' ')) txt[--n] = '\0';
    printf("BLE: recibido '%s'\n", txt);

    if (strcmp(txt, "reiniciar") == 0 || strcmp(txt, "salir") == 0) {
        ble_reiniciar = true;
        snprintf(ble_ultimo_resultado, sizeof(ble_ultimo_resultado), "Reiniciando");
        return;
    }

    if (strcmp(txt, "borrar") == 0) {
        config_borrar_cambios_ble();
        snprintf(ble_ultimo_resultado, sizeof(ble_ultimo_resultado), "Vuelta a config.h");
        return;
    }

    int cambiados = 0, errores = 0;
    if (txt[0] == '{') {
        cJSON *obj = cJSON_Parse(txt);
        cJSON *item;
        cJSON_ArrayForEach(item, obj) {
            char valor[130];
            if (texto_json(item, valor, sizeof(valor)) && config_cambiar_ble(item->string, valor)) cambiados++;
            else errores++;
        }
        cJSON_Delete(obj);
    } else {
        char *igual = strchr(txt, '=');
        if (igual) {
            *igual = '\0';
            if (config_cambiar_ble(txt, igual + 1)) cambiados++;
            else errores++;
        }
    }

    if (cambiados > 0 && errores == 0) {
        snprintf(ble_ultimo_resultado, sizeof(ble_ultimo_resultado), "Guardado (%d)", cambiados);
    } else if (cambiados > 0) {
        snprintf(ble_ultimo_resultado, sizeof(ble_ultimo_resultado), "Guardado %d, %d no validos", cambiados, errores);
    } else {
        snprintf(ble_ultimo_resultado, sizeof(ble_ultimo_resultado), "Orden no valida");
    }
}

static int ble_acceso_config(uint16_t conn, uint16_t attr, struct ble_gatt_access_ctxt *ctxt, void *arg)
{
    ble_ultima_actividad = esp_timer_get_time();

    if (ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR) {
        char *json = config_a_json(true);
        char txt[700];
        snprintf(txt, sizeof(txt), "{\"resultado\":\"%s\",\"config\":%s}",
                 ble_ultimo_resultado, json ? json : "{}");
        free(json);
        return os_mbuf_append(ctxt->om, txt, strlen(txt)) == 0 ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
    }
    if (ctxt->op == BLE_GATT_ACCESS_OP_WRITE_CHR) {
        char buf[512];
        uint16_t len = 0;
        if (ble_hs_mbuf_to_flat(ctxt->om, buf, sizeof(buf) - 1, &len) != 0) {
            return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
        }
        buf[len] = '\0';
        ble_procesar_orden(buf);
        return 0;
    }
    return BLE_ATT_ERR_UNLIKELY;
}

static const struct ble_gatt_svc_def servicios_ble[] = {
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = &UUID_SERVICIO.u,
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = &UUID_CONFIG.u,
                .access_cb = ble_acceso_config,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_WRITE,
            },
            { 0 }
        },
    },
    { 0 }
};

static void ble_anunciar(void);

static int ble_evento_gap(struct ble_gap_event *ev, void *arg)
{
    switch (ev->type) {
    case BLE_GAP_EVENT_CONNECT:
        if (ev->connect.status == 0) {
            printf("BLE: movil conectado\n");
            ble_ultima_actividad = esp_timer_get_time();
        } else {
            ble_anunciar();
        }
        break;
    case BLE_GAP_EVENT_DISCONNECT:
        printf("BLE: movil desconectado\n");
        ble_anunciar();
        break;
    case BLE_GAP_EVENT_ADV_COMPLETE:
        ble_anunciar();
        break;
    default:
        break;
    }
    return 0;
}

static void ble_anunciar(void)
{
    struct ble_hs_adv_fields campos = {0};
    const char *nombre = ble_svc_gap_device_name();
    campos.flags = BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP;
    campos.name = (uint8_t *)nombre;
    campos.name_len = strlen(nombre);
    campos.name_is_complete = 1;
    ble_gap_adv_set_fields(&campos);

    struct ble_gap_adv_params params = {0};
    params.conn_mode = BLE_GAP_CONN_MODE_UND;
    params.disc_mode = BLE_GAP_DISC_MODE_GEN;
    ble_gap_adv_start(ble_tipo_dir, NULL, BLE_HS_FOREVER, &params, ble_evento_gap, NULL);
}

static void ble_sincronizado(void)
{
    ble_hs_id_infer_auto(0, &ble_tipo_dir);
    ble_anunciar();
    printf("BLE: anunciando como 'CIM41-Config'\n");
}

static void tarea_ble(void *arg)
{
    nimble_port_run();
    nimble_port_freertos_deinit();
}

/* Modo configuración: no vuelve nunca, termina reiniciando el ESP32 */
void modo_configuracion_ble(void)
{
    printf("\n=== MODO CONFIGURACION POR BLUETOOTH ===\n");
    pedir_modo_config(false);   /* el próximo arranque ya es normal */

    if (nimble_port_init() != ESP_OK) {
        printf("BLE: error al iniciar, se reinicia\n");
        esp_restart();
    }
    ble_hs_cfg.sync_cb = ble_sincronizado;
    ble_svc_gap_init();
    ble_svc_gatt_init();
    ble_gatts_count_cfg(servicios_ble);
    ble_gatts_add_svcs(servicios_ble);
    ble_svc_gap_device_name_set("CIM41-Config");
    nimble_port_freertos_init(tarea_ble);

    ble_ultima_actividad = esp_timer_get_time();
    bool encendido = false;
    while (1) {
        /* LED morado parpadeando mientras se configura */
        encendido = !encendido;
        led(encendido, 0, encendido);
        vTaskDelay(pdMS_TO_TICKS(500));

        if (ble_reiniciar) {
            vTaskDelay(pdMS_TO_TICKS(500));   /* que salga la respuesta BLE */
            esp_restart();
        }
        /* Si ya hay una configuración válida, salir tras 3 minutos sin uso */
        int64_t inactivo_s = (esp_timer_get_time() - ble_ultima_actividad) / 1000000;
        if (config_completa() && inactivo_s > CONFIG_TIMEOUT_S) {
            printf("BLE: tiempo agotado, arrancando en modo normal\n");
            esp_restart();
        }
    }
}

#else  /* Bluetooth desactivado en el sdkconfig */

void modo_configuracion_ble(void)
{
    pedir_modo_config(false);
    printf("\n*** Modo configuracion pedido, pero el Bluetooth esta desactivado en el sdkconfig.\n"
           "*** Activalo en menuconfig (Component config -> Bluetooth -> NimBLE) o borra sdkconfig.\n"
           "*** Se arranca en modo normal con los valores de config.h.\n\n");
}

#endif /* CONFIG_BT_NIMBLE_ENABLED */

void bluetooth_liberar_memoria(void)
{
#if CONFIG_BT_NIMBLE_ENABLED
    esp_bt_mem_release(ESP_BT_MODE_BTDM);  /* Bluetooth no se usa: se libera su RAM */
#endif
}
