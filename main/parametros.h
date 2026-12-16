#ifndef PARAMETROS_H
#define PARAMETROS_H


#define FW_TITLE       "CIM41-M05"
#define FW_VERSION     "1.3.0"

#define ANGSTROM_PELIGRO    2.5       /* I < 2.5 -> muy favorable a incendio */
#define ANGSTROM_SEGURO     4.0       /* I > 4.0 -> incendio improbable      */
#define MUESTRAS_BASELINE   25        /* entre 20 y 30 medidas en aire limpio */
#define PRECALENTAMIENTO_S  20        /* calentar el MQ-135 antes de calibrar */
#define PERIODO_MS          2000      /* muestreo en alerta (el DHT-22 necesita >= 2 s) */
#define ENVIO_PREALERTA_S   10        /* envío a ThingsBoard en PRE-ALERTA */
#define BAJADA_AVISO_S      60        /* tiempo estable antes de avisar de que baja el nivel */
#define CONFIG_TIMEOUT_S    180       /* el modo configuración BLE se cierra tras 3 min sin uso */

#endif
