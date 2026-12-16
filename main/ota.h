#ifndef OTA_H
#define OTA_H

#include "cJSON.h"

void comprobar_ota_terminada(void);
void procesar_atributos(cJSON *raiz);
const char *iniciar_ota(const char *url_rpc);

#endif
