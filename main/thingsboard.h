#ifndef THINGSBOARD_H
#define THINGSBOARD_H

#include <stdbool.h>
#include <stdint.h>
#include "sensores.h"
#include "riesgo.h"
#include "energia.h"

void iniciar_mqtt(void);
bool thingsboard_conectado(void);
void thingsboard_publicar_json(const char *json);
void thingsboard_fijar_baseline(int baseline);
/* Devuelve si corresponde enviar en este ciclo, haya conexión o no. */
bool thingsboard_procesar_ciclo(int64_t ahora, const lectura_t *lectura,
                                const evaluacion_t *riesgo, int baseline,
                                const politica_energia_t *politica);

#endif
