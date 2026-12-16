idf_component_register(SRCS "main.c"
                            "configuracion.c"
                            "sensores.c"
                            "riesgo.c"
                            "actuadores.c"
                            "bluetooth.c"
                            "energia.c"
                            "wifi.c"
                            "avisos.c"
                            "thingsboard.c"
                            "ota.c"
                       INCLUDE_DIRS "."
                       PRIV_REQUIRES driver esp_timer esp_wifi esp_netif nvs_flash esp_pm
                                     mqtt app_update esp_https_ota esp_http_client
                                     mbedtls json bt)
