#include "wifi.h"
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "configuracion.h"

static volatile bool wifi_ok = false;
static char ip_txt[16] = "-";

void modo_wifi(bool alerta)
{
    static int actual = -1;
    if (actual == (int)alerta) return;
    actual = alerta;
    esp_wifi_set_ps(alerta ? WIFI_PS_MIN_MODEM : WIFI_PS_MAX_MODEM);
}


static void evento_wifi(void *arg, esp_event_base_t base, int32_t id, void *datos)
{
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        wifi_ok = false;
        printf("WiFi desconectado, reintentando...\n");
        esp_wifi_connect();
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t *e = (ip_event_got_ip_t *)datos;
        snprintf(ip_txt, sizeof(ip_txt), IPSTR, IP2STR(&e->ip_info.ip));
        wifi_ok = true;
        printf("WiFi conectado, IP = %s\n", ip_txt);
    }
}

void iniciar_wifi(void)
{
    esp_netif_init();
    esp_event_loop_create_default();
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&init);
    esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, evento_wifi, NULL);
    esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, evento_wifi, NULL);

    wifi_config_t wc = {0};
    strncpy((char *)wc.sta.ssid, config_obtener()->wifi_ssid, sizeof(wc.sta.ssid));
    strncpy((char *)wc.sta.password, config_obtener()->wifi_pass, sizeof(wc.sta.password));
    wc.sta.listen_interval = 3;            /* modem sleep: escucha 1 de cada 3 beacons */
    esp_wifi_set_mode(WIFI_MODE_STA);
    esp_wifi_set_config(WIFI_IF_STA, &wc);
    esp_wifi_start();
    modo_wifi(false);
}

int leer_rssi(void)
{
    wifi_ap_record_t ap;
    if (esp_wifi_sta_get_ap_info(&ap) == ESP_OK) return ap.rssi;
    return -100;
}

const char *wifi_ip(void)
{
    return ip_txt;
}
