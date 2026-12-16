
#ifndef CONFIG_H
#define CONFIG_H

/* Nombre del nodo (aparece en ThingsBoard y en los avisos) */
#define CFG_NOMBRE              "CIM41-M05 Nodo 1"

/* WiFi */
#define CFG_WIFI_SSID           "SBC"
#define CFG_WIFI_PASS           "SBCwifi$"

#define CFG_TB_MQTT_URI         "mqtt://eu.thingsboard.cloud"
#define CFG_TB_HTTP_URL         "https://eu.thingsboard.cloud"     /* solo para descargar la OTA */
#define CFG_TB_TOKEN            "s0mjso9nxwiqejbzsa68"

/* Umbrales */
#define CFG_REGLA30_TEMP        30.0    /* T > 30 ºC              */
#define CFG_REGLA30_HUM         30.0    /* HR < 30 %              */
#define CFG_FACTOR_HUMO         1.4     /* gas > Baseline * 1.4   */

/* Gestión de consumo en estado SEGURO */
#define CFG_MUESTREO_SEGURO_MS  5000    /* leer sensores cada 5 s        */
#define CFG_ENVIO_SEGURO_S      30      /* enviar a ThingsBoard cada 30 s */

#endif
