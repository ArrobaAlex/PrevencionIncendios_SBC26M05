#include "avisos.h"
#include <stdint.h>
#include <stdio.h>
#include "esp_timer.h"
#include "parametros.h"

static nivel_t nivel_avisado = SEGURO;

bool hay_que_avisar(nivel_t nivel)
{
    static int64_t bajada_desde = 0;
    int64_t ahora = esp_timer_get_time();

    if (nivel > nivel_avisado) {
        bajada_desde = 0;
        return true;
    }
    if (nivel < nivel_avisado) {
        if (bajada_desde == 0) bajada_desde = ahora;
        return ahora - bajada_desde > (int64_t)BAJADA_AVISO_S * 1000000;
    }
    bajada_desde = 0;
    return false;
}

void aviso_enviado(nivel_t nivel)
{
    printf(">>> AVISO enviado a ThingsBoard: %s -> %s\n",
           nombre_nivel(nivel_avisado), nombre_nivel(nivel));
    nivel_avisado = nivel;
}
