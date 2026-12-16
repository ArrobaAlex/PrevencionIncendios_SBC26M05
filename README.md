# CIM41-M05 — Nodo IoT de alerta temprana de incendios forestales

Firmware para ESP32 con ESP-IDF. El programa lee un DHT-22, un MQ-135 y un
sensor de llama, calcula el nivel de alerta, controla el LED RGB y el zumbador,
y publica información en ThingsBoard. Admite configuración BLE, NVS y OTA.

## Estructura modular

Todos los módulos se encuentran en `main/`. Las cabeceras `.h` declaran las
interfaces que usan otros módulos; las funciones auxiliares y el estado
interno permanecen privados (`static`) en su fichero `.c`.

| Módulo | Responsabilidad |
| --- | --- |
| `main.c` | Arranque, selección del modo de configuración, secuencia del ciclo y monitor serie. |
| `configuracion.c/.h` | Configuración en ejecución, valores por defecto, persistencia NVS, cambios BLE y bandera de arranque. |
| `sensores.c/.h` | DHT-22, MQ-135, calibración, lectura de llama e interrupción de despertar. |
| `riesgo.c/.h` | Normalización, índice de Angström, regla 30, confianza y nivel de alerta. |
| `actuadores.c/.h` | Inicialización, LED RGB, zumbador y destello en estado seguro. |
| `bluetooth.c/.h` | Servicio NimBLE y modo de configuración; alternativa cuando BLE está desactivado. |
| `energia.c/.h` | Gestión DFS/light sleep, bloqueo de CPU y política de muestreo/envío. |
| `wifi.c/.h` | Conexión WiFi, reconexión, dirección IP, RSSI y modem sleep. |
| `avisos.c/.h` | Avisos inmediatos de subida y temporización de bajadas. |
| `thingsboard.c/.h` | MQTT, atributos, telemetría y recepción de RPC. |
| `ota.c/.h` | Atributos de firmware, descarga, progreso, validación y actualización OTA. |
| `config.h` | Valores por defecto editables, conservados del proyecto original. |
| `hardware.h` | Pines GPIO y canal ADC originales. |
| `parametros.h` | Constantes del firmware, tiempos y umbrales fijos originales. |

## Flujo de ejecución

1. `app_main()` inicializa NVS, configuración y periféricos.
2. Comprueba el botón BOOT y la necesidad de entrar en configuración BLE.
3. Configura el ahorro de energía, WiFi y MQTT; calibra el MQ-135.
4. Cada ciclo obtiene una `lectura_t` de los sensores y una `evaluacion_t`
   mediante `evaluar_riesgo()`.
5. Actualiza los actuadores, calcula la `politica_energia_t`, aplica el modo
   WiFi y solicita el envío de telemetría y avisos a ThingsBoard.
6. Espera al siguiente ciclo, con posibilidad de despertar por la llama.

El cliente MQTT reside en ThingsBoard. El módulo OTA recibe de él los
atributos y órdenes de actualización; publica su estado a través de
`thingsboard_publicar_json()`. No se duplica la conexión MQTT.

## Compilación y pruebas

Desde una terminal configurada con la misma versión de ESP-IDF que utilizaba
el proyecto original:

```sh
idf.py set-target esp32
idf.py build
```

`main/CMakeLists.txt` registra todos los módulos. Se mantienen `sdkconfig.defaults`,
la tabla de particiones, los valores de configuración, la versión del firmware,
los pines y el protocolo MQTT del original.

Las pruebas de lógica en `tests/` no forman parte del firmware. En un equipo con
un compilador C y una terminal POSIX se ejecutan con:

```sh
sh tests/run.sh
```

Comprueban las ocho combinaciones de señales de riesgo, los límites de
normalización, el umbral de humo y el comportamiento temporal de los avisos
con un reloj simulado. En la revisión también se comparó la implementación de
riesgo con el código original (1.004.850 casos), con resultados idénticos.
La compilación real con ESP-IDF y la validación en el ESP32 están pendientes.

**Nota de seguridad:** `config.h` conserva las credenciales del original. No
publicar el proyecto con credenciales reales; rotarlas si han sido expuestas.

## Información original de la plantilla

ESP-IDF template app
====================

This is a template application to be used with [Espressif IoT Development Framework](https://github.com/espressif/esp-idf).

Please check [ESP-IDF docs](https://docs.espressif.com/projects/esp-idf/en/latest/get-started/index.html) for getting started instructions.

*Code in this repository is in the Public Domain (or CC0 licensed, at your option.)
Unless required by applicable law or agreed to in writing, this
software is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR
CONDITIONS OF ANY KIND, either express or implied.*
