#ifndef WIFI_H
#define WIFI_H

#include <stdbool.h>

void iniciar_wifi(void);
void modo_wifi(bool alerta);
int leer_rssi(void);
const char *wifi_ip(void);

#endif 
