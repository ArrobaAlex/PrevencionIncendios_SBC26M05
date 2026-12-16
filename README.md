# Sistema IoT de Alerta Temprana para la Prevención de Incendios Forestales (CIM41-M05)

**Sistemas Basados en Computador (SBC) · Grado en Ingeniería de Computadores**<br>
ETSI Sistemas Informáticos · Universidad Politécnica de Madrid

## 1. Grupo: SBC26M05

**Espacio de trabajo:** [RELLENAR: SharePoint SBC26M05](https://RELLENAR)

| Miembro | Nombre y apellidos |
| :--- | :--- |
| 1 | Alejandro Corona |
| 2 | Alejandro Cañete |
| 3 | Alejandro Rosado |
| 4 | Jesús Téllez |

## 2. Objetivo del proyecto

Desarrollar el prototipo de un nodo IoT que vigile de forma continua zonas con riesgo de incendio forestal, muchas de ellas sin sistemas de prevención. El nodo mide temperatura, humedad, gases y presencia de llama para reconocer condiciones favorables al fuego y detectar focos en su fase inicial. Según el nivel de alerta, avisa en el lugar con un LED y un zumbador, y a distancia mediante ThingsBoard y Telegram. El diseño podría ampliarse a una red completa de detección.

## 3. Foto del proyecto final

| Proyecto final | Montaje en el entrenador |
| :---: | :---: |
| **RELLENAR:** foto del proyecto final | **RELLENAR:** foto del montaje |

## 4. Lista de componentes (Bill of Materials, BOM)

| Componente / modelo | Fabricante | Ref. fabricante | Cantidad | Función | Proveedor |
| :--- | :--- | :---: | ---: | :--- | :--- |
| ESP32-WROOM-32 (placa de desarrollo) | Espressif\* | ESP32-WROOM-32 | 1 | Procesamiento y comunicaciones | [BricoGeek](https://tienda.bricogeek.com/arduino-compatibles/1274-nodemcu-esp32-wroom-wifi-bluetooth.html) |
| DHT-22 | Aosong\* | AM2302 | 1 | Temperatura y humedad (1 hilo) | [BricoGeek](https://tienda.bricogeek.com/sensores-temperatura/1839-modulo-sensor-temperatura-y-humedad-dht22-am2302.html) |
| MQ-135 (módulo con salida AO) | Winsen\* | MQ135 | 1 | Gases y humo (analógica) | [TiendaTec](https://www.tiendatec.es/maker-zone/modulos/1563-modulo-sensor-mq-135-deteccion-calidad-aire-8472496020862.html) |
| Sensor de llama infrarrojo (salida DO) | Genérico | — | 1 | Presencia de llama (digital) | [Leantec](https://leantec.es/tienda/modulo-sensor-llama-fuego-yg1006-ir-flame-regulable-760nm-1100nm-arduino-flame/) |
| LED RGB de cátodo común | Genérico | — | 1 | Indicador visual del nivel de alerta | [BricoGeek](https://tienda.bricogeek.com/componentes/62-diodo-led-tricolor-rgb-5mm.html) |
| Zumbador activo | Genérico | — | 1 | Alarma acústica | [TiendaTec](https://www.tiendatec.es/electronica/componentes/buzzers/654-buzzer-zumbador-activo-electromagnetico-5v-8406541370015.html) |
| Resistencias, protoboard y cables Dupont | Genérico | — | ND | Montaje y conexiones | Taller SBC |

\* Fabricante del sensor o del módulo; la placa que lo monta puede ser de otra marca. ND = no disponible.

El material procede del taller de la asignatura y los enlaces llevan a equivalentes comerciales. El anteproyecto preveía un sensor MQ-2, que se sustituyó por el MQ-135 por disponibilidad en el taller.

## 5. Arquitectura del sistema (SysML)

### 5.1. Diagrama de definición de bloques (BDD)

![Diagrama de definición de bloques (BDD) del nodo CIM41-M05](https://github.com/user-attachments/assets/f24460f6-7786-416f-996d-305080307a76)

<p align="center"><b>bdd [Sistema] CIM41-M05 — definición de bloques</b></p>

```mermaid
%%{init: {'theme':'base','themeVariables':{'fontFamily':'Times New Roman, Times, serif','fontSize':'16px','primaryColor':'#eef4fa','primaryBorderColor':'#5b7085','primaryTextColor':'#111111','lineColor':'#5b7085','edgeLabelBackground':'#ffffff','clusterBkg':'#ffffff','clusterBorder':'#b9c4d0','titleColor':'#111111'},'class':{'hideEmptyMembersBox':true,'rankSpacing':65,'nodeSpacing':35}}}%%
classDiagram
    direction TB

    class Sistema["Sistema CIM41-M05"] { <<block>> }
    class Nodo["Nodo de detección"] { <<block>> }
    class ESP32["ESP32-WROOM-32<br>CPU · Wi-Fi · BLE"] { <<block>> }
    class Sensor["Sensor<br>Temperatura, humedad, gases y llama"] { <<block>> }
    class Actuador["Actuador<br>Luz y sonido"] { <<block>> }
    class Firmware["Firmware CIM41-M05<br>v1.3.0 · ESP-IDF"] { <<block>> }
    class DHT22["DHT-22<br>GPIO4"] { <<block>> }
    class MQ135["MQ-135<br>GPIO34"] { <<block>> }
    class Llama["Sensor de llama IR<br>GPIO27"] { <<block>> }
    class LED["LED RGB<br>GPIO16 · 17 · 18"] { <<block>> }
    class Zumbador["Zumbador<br>GPIO25"] { <<block>> }

    Sistema *-- Nodo : 1..* (1 en prototipo)
    Nodo *-- ESP32 : 1
    Nodo *-- Sensor : 3
    Nodo *-- Actuador : 2
    Nodo *-- Firmware : 1
    Sensor <|-- DHT22
    Sensor <|-- MQ135
    Sensor <|-- Llama
    Actuador <|-- LED
    Actuador <|-- Zumbador
```

El sistema se compone de uno o más nodos de detección. El prototipo incluye uno, formado por un ESP32 con su firmware, tres sensores y dos actuadores.

### 5.2. Diagrama de bloques internos (IBD)

<p align="center"><b>ibd [Sistema] CIM41-M05 — interfaces y flujos</b></p>

```mermaid
%%{init: {'theme':'base','themeVariables':{'fontFamily':'Times New Roman, Times, serif','fontSize':'16px','primaryColor':'#eef4fa','primaryBorderColor':'#5b7085','primaryTextColor':'#111111','lineColor':'#5b7085','edgeLabelBackground':'#ffffff','clusterBkg':'#ffffff','clusterBorder':'#b9c4d0','titleColor':'#111111'},'flowchart':{'wrappingWidth':320}}}%%
flowchart TB
    subgraph nodo["Nodo CIM41-M05 (prototipo: 1 dispositivo)"]
        dht("dht : DHT-22<br>Temperatura y humedad")
        mq("mq : MQ-135<br>Gases y humo")
        ir("ir : Sensor de llama IR<br>Fuego cercano")
        uc("uc : ESP32-WROOM-32<br>Firmware v1.3.0<br>Índice de Angström y confianza C")
        led("led : LED RGB<br>Color según el nivel")
        bz("bz : Zumbador<br>Alarma acústica")
    end
    tb("«external»<br>ThingsBoard Cloud<br>Paneles · reglas · alarmas · OTA")
    movil("«external»<br>Móvil · nRF Connect")
    tg("«external»<br>Telegram · Bot API")
    usuario("«external»<br>Usuario")

    dht -->|"T y HR · GPIO4"| uc
    mq -->|"Gas · GPIO34"| uc
    ir -->|"Llama · GPIO27"| uc
    uc -->|"GPIO16 · 17 · 18"| led
    uc -->|"GPIO25"| bz
    uc <-->|"MQTT: telemetría,<br>avisos y RPC<br>HTTPS: firmware OTA"| tb
    uc <-.->|"Bluetooth LE:<br>configuración"| movil
    tb -->|"Avisos de nivel"| tg
    tg -->|"Mensajes"| usuario
    tb <-->|"Panel web"| usuario
    movil <-.->|"Parámetros"| usuario

    classDef externo fill:#fff3d9,stroke:#8a7f66,color:#111111
    class tb,movil,tg,usuario externo
```

Los sensores entregan sus lecturas al ESP32, que evalúa el riesgo y actúa sobre el LED y el zumbador. El nodo se conecta por Wi-Fi a ThingsBoard, y Telegram se integra a través de las reglas de ThingsBoard, no directamente con el ESP32. El Bluetooth solo se activa en el modo configuración.

### 5.3. Arquitectura lógica del firmware

<p align="center"><b>Vista lógica del firmware CIM41-M05 — módulos</b></p>

```mermaid
%%{init: {'theme':'base','themeVariables':{'fontFamily':'Times New Roman, Times, serif','fontSize':'16px','primaryColor':'#eef4fa','primaryBorderColor':'#5b7085','primaryTextColor':'#111111','lineColor':'#5b7085','edgeLabelBackground':'#ffffff','clusterBkg':'#ffffff','clusterBorder':'#b9c4d0','titleColor':'#111111'},'flowchart':{'nodeSpacing':18,'rankSpacing':60}}}%%
flowchart TB
    main("main/main.c<br>Arranque y ciclo principal")
    ble("bluetooth.c<br>Configuración<br>por BLE")
    ener("energia.c<br>DFS, light sleep<br>e intervalos")
    sens("sensores.c<br>DHT-22, MQ-135<br>y llama")
    riesgo("riesgo.c<br>Angström<br>e índice C")
    act("actuadores.c<br>LED RGB<br>y zumbador")
    tb("thingsboard.c<br>MQTT, telemetría<br>y RPC")
    wifi("wifi.c<br>Conexión y<br>modem sleep")
    conf("configuracion.c<br>config.h + cambios en NVS")
    hw("hardware.h<br>Pines y canal ADC")
    avis("avisos.c<br>Cuándo avisar")
    ota("ota.c<br>Descarga y verificación")

    main --> ble & ener & sens & riesgo & act & tb & wifi
    ble --> conf
    ener --> conf
    sens --> hw
    act --> hw
    tb --> avis
    tb --> ota
```

En cada ciclo, `main.c` lee los sensores, evalúa el riesgo, actualiza los actuadores, aplica la política de consumo y publica la telemetría. El nodo lee los sensores cada 5 s en nivel SEGURO y cada 2 s en los demás; si el sensor de llama se activa, una interrupción adelanta el ciclo. El diagrama muestra las dependencias principales: la mayoría de los módulos consulta además `configuracion.c`.

### 5.4. Parámetros técnicos del firmware

| Parámetro | Valor configurado | Referencia |
| :--- | :--- | :--- |
| ESP-IDF | **RELLENAR** (la muestra `idf.py --version`) | — |
| Firmware | `CIM41-M05`, versión 1.3.0 | [parametros.h](main/parametros.h) |
| Frecuencia de la CPU | 40–160 MHz (DFS) | [energia.c](main/energia.c) |
| Intervalo de muestreo | 5 s en SEGURO; 2 s en el resto | [config.h](main/config.h), [parametros.h](main/parametros.h) |
| Intervalo de envío | 30 s en SEGURO; 10 s en PRE-ALERTA; cada ciclo desde SOSPECHA | [config.h](main/config.h), [energia.c](main/energia.c) |
| ADC del MQ-135 | 12 bits, atenuación de 12 dB, media de 16 lecturas | [sensores.c](main/sensores.c) |
| Calibración del MQ-135 | 25 muestras tras 20 s de precalentamiento | [parametros.h](main/parametros.h) |
| Umbral de humo | 1,4 × *baseline* | [config.h](main/config.h) |
| Índice de Angström | Peligro por debajo de 2,5; improbable por encima de 4,0 | [parametros.h](main/parametros.h) |
| Regla de los 30 | T > 30 °C y HR < 30 % | [config.h](main/config.h) |
| Espera para avisar de una bajada | Más de 60 s por debajo del último nivel notificado| [parametros.h](main/parametros.h) |
| Cierre del modo configuración | Más de 180 s de inactividad si la configuración es válida | [parametros.h](main/parametros.h) |
| MQTT | `eu.thingsboard.cloud`, QoS 1, *keepalive* de 60 s | [config.h](main/config.h), [thingsboard.c](main/thingsboard.c) |
| Particiones OTA | `ota_0`, `ota_1` (1920 KiB cada una) | [partitions.csv](partitions.csv) |

### 5.5. Algoritmo de detección

El nodo aplica las fórmulas del anteproyecto, implementadas en [riesgo.c](main/riesgo.c).

**Clima.** El índice de inflamabilidad de Angström (*I*) combina la humedad relativa *H* (%) y la temperatura *T* (°C) que mide el DHT-22:

```math
I = \frac{H}{20} + \frac{27 - T}{10}
```

Con *I* > 4,0 un incendio es improbable; con *I* < 2,5 las condiciones son muy favorables al fuego. El nodo comprueba además la regla de los 30: temperatura superior a 30 °C y humedad inferior al 30 %. Cuando se cumple, el índice ya es menor que 1,2, así que la regla señala el caso más grave; se publica aparte como `regla30`.

**Humo.** Al arrancar, el nodo toma 25 muestras del MQ-135 en aire limpio y usa su media como referencia (*baseline*). Hay humo cuando la lectura supera esa referencia en un 40 %, dentro del margen del 30 % al 50 % previsto en el anteproyecto.

**Validación cruzada.** Cada señal vale 0 (seguro) o 1 (umbral superado):

| Señal | Vale 1 cuando |
| :--- | :--- |
| S<sub>clima</sub> | *I* < 2,5, o se cumple la regla de los 30 |
| S<sub>humo</sub> | La lectura del MQ-135 supera 1,4 × *baseline* |
| S<sub>llama</sub> | El sensor infrarrojo detecta llama |

El índice de confianza (*C*) pondera las tres señales y fija el nivel de alerta:

```math
C = 0{,}20 \cdot S_{\mathrm{clima}} + 0{,}40 \cdot S_{\mathrm{humo}} + 0{,}40 \cdot S_{\mathrm{llama}}
```

| *C* | Nivel | Se cumple | LED RGB | Zumbador |
| :---: | :--- | :--- | :--- | :---: |
| 0 | SEGURO | Ninguna señal | Destello verde | No |
| 0,20 | PRE-ALERTA | Solo el clima | Amarillo | No |
| 0,40 | SOSPECHA | Solo el humo o solo la llama | Azul | No |
| ≥ 0,60 | FUEGO CONFIRMADO | Dos o más señales | Rojo | Sí |

En la implementación se utilizan los umbrales de 0,19 0,39 y 0,59 para evitar errores de clasificación derivados de la precisión de las operaciones en coma flotante. Estos umbrales no modifican los niveles de confianza definidos en el anteproyecto.

**Normalización.** Las lecturas también se envían a ThingsBoard en una escala de 0 a 1, que no interviene en el nivel de alerta:

```math
T_n = \frac{T + 40}{120} \qquad H_n = \frac{H}{100} \qquad G_n = \frac{\mathrm{lectura} - \mathrm{baseline}}{4095 - \mathrm{baseline}}
```
Los valores normalizados se limitan al intervalo comprendido entre 0 y 1. Esta normalización se utiliza únicamente para la representación de los datos en ThingsBoard y no interviene en la clasificación del nivel de alerta.

### 5.6. Diagrama de estados

![Diagrama de estados del nodo CIM41-M05](https://github.com/user-attachments/assets/b7bc4d7e-8f2f-4c89-88c4-b2615f492f67)

## 6. Diseño electrónico y conexiones

### 6.1. Circuito esquemático

![Circuito esquemático del nodo en Cirkit Designer](https://github.com/user-attachments/assets/78cb7088-2fa9-4345-a32f-12e9a22c5667)

```mermaid
%%{init: {'theme':'base','themeVariables':{'fontFamily':'Times New Roman, Times, serif','fontSize':'16px','primaryColor':'#eef4fa','primaryBorderColor':'#5b7085','primaryTextColor':'#111111','lineColor':'#5b7085','edgeLabelBackground':'#ffffff','clusterBkg':'#ffffff','clusterBorder':'#b9c4d0','titleColor':'#111111'},'flowchart':{'rankSpacing':130,'nodeSpacing':45}}}%%
flowchart LR
    dht["<b>DHT-22</b><br>VCC: 3V3 · GND"]
    mq["<b>MQ-135</b><br>VCC: 5V · GND"]
    ir["<b>Sensor de llama IR</b><br>VCC: 3V3 · GND"]
    esp["<b>ESP32-WROOM-32</b><br><br>Alimentación:<br>3V3 · 5V (VIN) · GND<br><br>Botón BOOT:<br>GPIO0, en la placa"]
    led["<b>LED RGB</b><br>Cátodo común: GND<br>Una resistencia por color"]
    bz["<b>Zumbador activo</b><br>–: GND"]

    dht ---|"DATA – GPIO4"| esp
    mq ---|"AO – GPIO34"| esp
    ir ---|"DO – GPIO27"| esp
    esp ---|"GPIO16 – R"| led
    esp ---|"GPIO17 – G"| led
    esp ---|"GPIO18 – B"| led
    esp ---|"GPIO25 – +"| bz

    style esp fill:#2f4358,stroke:#1d2b3a,color:#ffffff
    linkStyle 0 stroke:#16808a,stroke-width:3px
    linkStyle 1 stroke:#d35400,stroke-width:3px
    linkStyle 2 stroke:#7d3c98,stroke-width:3px
    linkStyle 3 stroke:#d62828,stroke-width:3px
    linkStyle 4 stroke:#2a9d3c,stroke-width:3px
    linkStyle 5 stroke:#1d5fd1,stroke-width:3px
    linkStyle 6 stroke:#8a6238,stroke-width:3px
```

**Herramienta:** Mermaid

El circuito combina un sensor digital de un hilo, uno analógico y uno digital con interrupción. El LED RGB y el zumbador se encienden con la salida a nivel alto. El MQ-135 usa el ADC1 porque el ADC2 no está disponible con la Wi-Fi activa.

**RELLENAR:** confirmar con el montaje la alimentación de cada módulo, el valor de las resistencias del LED y si la salida AO del MQ-135 lleva divisor de tensión (alimentado a 5 V puede superar los 3,3 V que admite el GPIO34).

### 6.2. Pinout de conexiones

| Pin ESP32 | Componente(s) | Pin periférico | Señal / función |
| :--- | :--- | :--- | :--- |
| GPIO4 | DHT-22 | DATA | 1 hilo: temperatura y humedad, con pull-up interno |
| GPIO34 (ADC1_CH6) | MQ-135 | AO | Analógica: nivel de gases y humo |
| GPIO27 | Sensor de llama | DO | Digital: llama a nivel bajo, con interrupción |
| GPIO16 | LED RGB | R | Salida digital: rojo |
| GPIO17 | LED RGB | G | Salida digital: verde |
| GPIO18 | LED RGB | B | Salida digital: azul |
| GPIO25 | Zumbador | + | Salida digital: alarma acústica |
| GPIO0 | Botón BOOT (en la placa) | — | Entrada: modo configuración |
| 3V3 | DHT-22, sensor de llama | VCC | Alimentación 3,3 V |
| 5V (VIN) | MQ-135 | VCC | Alimentación 5 V |
| GND | Todos | GND, cátodo del LED y – del zumbador | Masa común |

## 7. Casos de uso y vídeos demostrativos

🎬 [RELLENAR: vídeo general del proyecto en SharePoint](https://RELLENAR)

La columna «Vídeo» indica el minuto y el segundo en los que aparece cada caso de uso.

| ID | Caso de uso | Acción del usuario o evento | Resultado esperado | Vídeo (MM:SS) | Evidencia visual |
| :---: | :--- | :--- | :--- | :---: | :--- |
| CU-01 | Configurar el nodo por Bluetooth | Pulsar BOOT en los 3 s siguientes al arranque, conectarse a `CIM41-Config` y escribir `clave=valor` | El parámetro se guarda en NVS y se aplica al reiniciar | MM:SS–MM:SS | Captura en 8.1 |
| CU-02 | Recoger y enviar telemetría | El nodo lee los sensores en cada ciclo | Las lecturas y el nivel de alerta llegan a ThingsBoard | MM:SS–MM:SS | Captura en 8.2 |
| CU-03 | Consultar los datos | Abrir el panel del nodo | Se visualizan las lecturas y el nivel de alerta | MM:SS–MM:SS | Captura en 8.2 |
| CU-04 | Detectar clima de riesgo | El índice de Angström baja de 2,5 o se cumple la regla de los 30 | PRE-ALERTA: LED amarillo y aviso de clima seco y caluroso | MM:SS–MM:SS | **RELLENAR** |
| CU-05 | Detectar un posible foco | Se activa solo el humo o solo la llama | SOSPECHA: LED azul y aviso de precaución | MM:SS–MM:SS | **RELLENAR** |
| CU-06 | Confirmar un fuego | Coinciden dos o más señales | FUEGO CONFIRMADO: LED rojo, zumbador y alerta crítica | MM:SS–MM:SS | **RELLENAR** |
| CU-07 | Recibir avisos en Telegram | Cambia el nivel de alerta | ThingsBoard crea o borra la alarma y envía el mensaje | MM:SS–MM:SS | Captura en 8.3 |
| CU-08 | Actualizar el firmware | Pulsar el botón de actualización del panel | El nodo descarga y verifica el firmware, y se reinicia con la versión nueva | MM:SS–MM:SS | **RELLENAR** |
| CU-09 | Ahorrar energía | El nivel es SEGURO | El nodo duerme entre lecturas y envía cada 30 s; una llama lo despierta al momento | MM:SS–MM:SS | **RELLENAR** |

## 8. EVIDENCIAS sobre implementación de los retos de la asignatura

**Sí** significa que la funcionalidad está implementada; **No\*** indica que no consta su implementación.

| Funcionalidad | ¿Implementado? | Descripción / evidencia |
| :--- | :---: | :--- |
| Sensores | Sí | DHT-22, MQ-135 y sensor de llama: temperatura, humedad, gases y fuego (CU-02) |
| Actuadores | Sí | LED RGB y zumbador según el nivel de alerta (CU-04, CU-05, CU-06) |
| Plataforma IoT | Sí | ThingsBoard Cloud mediante MQTT (CU-02, CU-03) |
| ↳ Paneles de monitorización de datos | Sí | Panel del nodo con botón de actualización (CU-03) |
| ↳ Alarmas y reglas | Sí | La cadena de reglas crea y borra la alarma, y envía el aviso (CU-07) |
| Punto de acceso para configurar Wi-Fi y/u otros parámetros | No\* | El nodo no abre un punto de acceso; estos parámetros se configuran por Bluetooth (CU-01) |
| Telegram unidireccional | Sí | Aviso automático en cada cambio de nivel (CU-07) |
| Telegram bidireccional | No\* | El firmware no recibe órdenes de Telegram; llegan desde el panel por RPC |
| Bluetooth | Sí | Servicio Bluetooth LE para configurar Wi-Fi, ThingsBoard, umbrales e intervalos (CU-01) |
| Actualización remota de firmware (OTA) | Sí | Descarga desde ThingsBoard al pulsar el botón del panel, con vuelta a la versión anterior si falla (CU-08) |
| Estrategias de ahorro de consumo | Sí | DFS, *light sleep*, *modem sleep* e intervalos según el nivel de alerta (CU-09) |

### 8.0. Trazabilidad de los retos en el código fuente

| Funcionalidad | Implementación documentada | Evidencia |
| :--- | :--- | :--- |
| Sensores | [DHT-22](main/sensores.c#L48-L75), [MQ-135](main/sensores.c#L79-L86), [calibración](main/sensores.c#L128-L145), [llama](main/sensores.c#L90-L104) | [Pines](main/hardware.h), CU-02 |
| Evaluación del riesgo | [Angström, señales e índice C](main/riesgo.c#L55-L78) | [Pruebas](tests/test_logica.c), CU-04 a CU-06 |
| Actuadores | [LED RGB y zumbador](main/actuadores.c#L19-L27) | CU-04 a CU-06 |
| IoT | [Cliente MQTT](main/thingsboard.c#L146-L156), [telemetría](main/thingsboard.c#L174-L211), [atributos](main/thingsboard.c#L33-L48), [RPC](main/thingsboard.c#L50-L82) | CU-02, CU-03 |
| Paneles y reglas | Configuración externa en ThingsBoard; exportaciones JSON no aportadas | CU-03, CU-07 |
| Bluetooth | [Modo configuración](main/bluetooth.c#L200-L236), [servicio GATT](main/bluetooth.c#L128-L142), [órdenes](main/bluetooth.c#L56-L101), [persistencia](main/configuracion.c#L147-L156) | CU-01 |
| Telegram unidireccional | Cadena de reglas externa; el firmware decide [cuándo avisar](main/avisos.c#L20-L35) | CU-07 |
| OTA | [Atributos](main/ota.c#L74-L91), [inicio](main/ota.c#L175-L201), [descarga y verificación](main/ota.c#L110-L173), [particiones](partitions.csv) | CU-08 |
| Bajo consumo | [DFS y *light sleep*](main/energia.c#L23-L41), [intervalos](main/energia.c#L53-L63), [*modem sleep*](main/wifi.c#L13-L19) | CU-09 |

### 8.1. Bluetooth y configuración

**RELLENAR:** captura de la configuración en nRF Connect

Los parámetros se cambian por Bluetooth LE desde una app como nRF Connect. El modo configuración se abre al pulsar BOOT en los 3 s siguientes al arranque (el LED parpadea en blanco), si falta la Wi-Fi o el token de ThingsBoard, o al recibir el RPC `modoConfiguracion`. Dentro de este modo el LED parpadea en morado y el nodo se anuncia como `CIM41-Config`, con una característica de lectura y escritura (`c1410002-1fb5-459e-8fcc-c5c9c331914b`).

| Orden | Efecto |
| :--- | :--- |
| `clave=valor` | Cambia un parámetro; por ejemplo, `wifi_ssid=MiRed` |
| `{"clave":"valor"}` | Cambia uno o varios parámetros en formato JSON |
| `borrar` | Recupera los valores de `config.h` |
| `reiniciar` | Sale del modo configuración y arranca con los cambios |

Las claves son `nombre`, `wifi_ssid`, `wifi_pass`, `tb_mqtt_uri`, `tb_http_url`, `tb_token`, `regla30_temp`, `regla30_hum`, `factor_humo`, `muestreo_seguro_ms` y `envio_seguro_s`. Los cambios persisten en NVS, y la contraseña y el token nunca se muestran al leer la configuración.

El modo configuración Bluetooth es independiente del modo de funcionamiento normal. Durante este modo se suspende temporalmente la lectura de los sensores y la detección de incendios. Una vez modificados los parámetros, el nodo se reinicia y comienza su funcionamiento normal con la configuración almacenada en NVS.
Si la configuración es válida y transcurren más de 180 segundos sin actividad Bluetooth, el nodo se reinicia automáticamente. Durante el funcionamiento normal, Bluetooth permanece desactivado para reducir el consumo energético y liberar memoria.

### 8.2. Plataforma IoT: paneles y reglas

**RELLENAR:** captura del panel de ThingsBoard

El nodo publica sus datos en ThingsBoard Cloud por MQTT y el panel los muestra. Cuando la telemetría incluye `aviso: 1`, la cadena de reglas crea o borra la alarma y envía el mensaje a Telegram.

| Canal | Contenido |
| :--- | :--- |
| Telemetría | `temperatura`, `humedad`, `gas`, `llama`, `angstrom`, `regla30`, `confianza`, `nivel`, `estado`, `aviso`, `rssi`, `modo_energia` y estado de la OTA, entre otros |
| Atributos | Nombre, IP, partición activa, fecha de compilación, umbrales, *baseline* e intervalos |
| RPC | `actualizarOTA`, `reiniciar` y `modoConfiguracion` |

**RELLENAR:** captura de la cadena de reglas

### 8.3. Telegram

El bot de Telegram envía avisos automáticamente a través de la cadena de reglas de ThingsBoard. Cuando corresponde generar un aviso, el nodo incluye el campo aviso:1 en la telemetría.
Las subidas respecto al último nivel notificado se avisan inmediatamente cuando existe conexión MQTT. Las bajadas se notifican cuando el nivel de alerta permanece por debajo del último novel notificado durante más de 60 segundos, evitando mensajes repetidos ante oscilaciones del riesgo.
Esta temporización afecta únicamente al envío de avisos y no retrasa la actualización del novel de alerta ni la actuación del LED y el zumbador.

**RELLENAR:** captura de un aviso en Telegram

### 8.4. Actualización remota del firmware (OTA)

El firmware se actualiza por Wi-Fi, sin conexión física con el nodo.

| Característica | Implementación |
| :--- | :--- |
| Plataforma de alojamiento del binario | ThingsBoard Cloud (paquete OTA asignado al nodo); admite otro servidor con el atributo `ota_url` |
| URL o repositorio del firmware | `https://eu.thingsboard.cloud/api/v1/<token>/firmware?title=<fw_title>&version=<fw_version>` |
| Protocolo de descarga | HTTPS con verificación de certificados; HTTP solo si la URL indicada lo usa |
| Actualización automática periódica | No |
| Frecuencia u horario de comprobación | No aplica |
| Actualización automática por evento | No. El nodo recibe los datos del firmware asignado, pero espera la orden del usuario |
| Actualización manual por el usuario | Sí |
| Mecanismo de activación manual | Botón del panel de ThingsBoard (RPC `actualizarOTA`) |
| Control de versiones | `FW_TITLE` y `FW_VERSION` en [parametros.h](main/parametros.h); el nodo publica la versión instalada al conectarse |

**Política de actualización:**

La actualización empieza solo cuando el usuario pulsa el botón del panel. El nodo descarga el firmware asignado, sin comparar antes la versión, y lo escribe en la partición OTA que no está en uso. Mientras tanto sigue vigilando y publica el progreso cada 5 %. Si la imagen es válida, se reinicia con ella y la confirma al conectarse a ThingsBoard. Si no llega a conectarse, el gestor de arranque recupera la versión anterior en el siguiente reinicio. Si la descarga falla, el nodo mantiene su versión y publica el estado `FAILED` con el motivo.

- [Implementación de la actualización OTA](main/ota.c)
- [RELLENAR: vídeo demostrativo de actualización OTA](https://RELLENAR) — MM:SS

### 8.5. Política de ahorro energético

El nodo no usa *deep sleep* porque debe mantener la conexión MQTT y reaccionar al momento ante una llama. Reduce el consumo con estas medidas:

- **CPU:** baja de 160 a 40 MHz cuando no hay trabajo (DFS) y entra en *light sleep* automático entre lecturas.
- **Wi-Fi:** usa *modem sleep*. En SEGURO y PRE-ALERTA la radio escucha una de cada tres balizas del router; desde SOSPECHA responde antes.
- **Muestreo y envío:** se espacian cuando no hay peligro, como muestra la tabla. Un cambio de nivel se envía al momento.
- **Bluetooth:** solo funciona en el modo configuración; en un arranque normal se libera su memoria.
- **LED:** en SEGURO da un destello de 60 ms por ciclo en lugar de quedarse encendido.

| Nivel | Muestreo | Envío a ThingsBoard | Wi-Fi |
| :--- | :---: | :---: | :---: |
| SEGURO | 5 s | 30 s | Ahorro máximo (`MAX_MODEM`) |
| PRE-ALERTA | 2 s | 10 s | Ahorro máximo (`MAX_MODEM`) |
| SOSPECHA y FUEGO CONFIRMADO | 2 s | Cada ciclo | Ahorro mínimo (`MIN_MODEM`) |

El sensor de llama despierta al ESP32 aunque esté dormido. Durante la lectura de los sensores y la OTA, la CPU se mantiene a 160 MHz para no falsear los tiempos del DHT-22 ni ralentizar la descarga.

El calefactor del MQ-135 consume hasta 950 mW según su [hoja de datos](https://www.winsen-sensor.com/manual/mq135.html) y está siempre encendido, porque el firmware no lo controla. Es lo que más limita la autonomía con batería.

## 9. Limitaciones y aspectos de mejora

| Limitación / mejora | Impacto | Mejora propuesta |
| :--- | :--- | :--- |
| Prototipo de un solo nodo | No acredita cobertura ni escalabilidad en una zona real | Desplegar varios nodos y medir alcance, carga y falsas alarmas |
| Comunicación solo por Wi-Fi | Muchas zonas forestales no tienen cobertura | Añadir LoRaWAN o NB-IoT |
| Un único sensor de llama | Solo cubre su ángulo de visión y puede confundir el sol u otras fuentes infrarrojas con fuego | Combinar varios sensores orientados en distintas direcciones |
| MQ-135 sin calibrar en ppm | La lectura es relativa y el sensor también reacciona a amoniaco, sulfuros y vapores de benceno | Calibrarlo con una referencia o añadir un sensor de partículas |
| *Baseline* calculado en cada arranque | El nodo tarda unos 28 s en empezar a vigilar y, si ya hay humo, el umbral queda mal ajustado | Guardar en NVS el último *baseline* válido y compararlo al arrancar |
| En clima seco basta una señal para confirmar fuego | Con 0,20 + 0,40 = 0,60, un falso positivo de humo o de llama activa la alarma | Exigir humo y llama, o que la señal se mantenga varios ciclos |
| Riesgo climático sin datos de viento | No valora cómo se propagaría el fuego: la [regla de los 30 completa](https://uchile.cl/noticias/200220/que-es-el-factor-30-30-30-que-favorece-la-propagacion-de-incendios) incluye viento de más de 30 km/h | Añadir un anemómetro o datos meteorológicos externos |
| Sin búfer de lecturas | La telemetría de un corte de conexión se pierde; solo se reintenta el aviso pendiente | Guardar las lecturas con marca de tiempo y enviarlas al reconectar |
| Consumo y autonomía no documentados | No se puede dimensionar una batería ni un panel solar | Medir la corriente en cada nivel y valorar un sensor de gas de menor consumo |
| MQTT sin TLS, Bluetooth sin emparejamiento y credenciales en `config.h` | Quien acceda a la red, al Bluetooth o al repositorio puede leer los datos o cambiar la configuración | Usar `mqtts://`, exigir un PIN en Bluetooth y sacar las credenciales del repositorio |
| Configuración Bluetooth excluyente | Durante la configuración se suspende temporalmente la monitorización de incendios. | Permitir la configuración de parámetros mediante una tarea concurrente, manteniendo activa la detección. |

## 10. Coste y dedicación reales

### 10.1. Coste en materiales

| Componente | Cantidad | Origen | Coste unitario real (€) | Importe pagado (€) | Reposición estimada (€) |
| :--- | ---: | :--- | ---: | ---: | ---: |
| ESP32-WROOM-32 | 1 | Taller SBC | ND | ND | 7,87 |
| DHT-22 | 1 | Taller SBC | ND | ND | 4,78 |
| MQ-135 | 1 | Taller SBC | ND | ND | 3,95 |
| Sensor de llama infrarrojo | 1 | Taller SBC | ND | ND | 1,65 |
| LED RGB | 1 | Taller SBC | ND | ND | 0,36 |
| Zumbador activo | 1 | Taller SBC | ND | ND | 0,65 |
| Resistencias, protoboard y cables Dupont | ND | Taller SBC | ND | ND | ND |
| **Total** | | | | **ND** | **19,26** |

ND = no disponible. La reposición se estima con los precios de las tiendas enlazadas en la sección 4, consultados en diciembre de 2026 y sin gastos de envío. El total no incluye las resistencias, la protoboard ni los cables.

### 10.2. Horas de trabajo reales (horas-persona)

| Actividad | A. Corona | A. Cañete | A. Rosado | J. Téllez | Total (h) |
| :--- | ---: | ---: | ---: | ---: | ---: |
| Selección de hardware y montaje | ND | ND | ND | ND | ND |
| Código de sensores y actuadores | ND | ND | ND | ND | ND |
| Algoritmo de riesgo y avisos | ND | ND | ND | ND | ND |
| Bluetooth y ahorro de energía | ND | ND | ND | ND | ND |
| Integración MQTT y OTA | ND | ND | ND | ND | ND |
| ThingsBoard y Telegram | ND | ND | ND | ND | ND |
| Pruebas, documentación y presentación | ND | ND | ND | ND | ND |
| **Total** | **ND** | **ND** | **ND** | **ND** | **ND** |

## 11. Versiones de software y librerías utilizadas

### 11.1. IDE

Espressif-IDE (basado en Eclipse), versión **RELLENAR**.

### 11.2. Framework, librerías y servicios

| Software o librería | Versión | Uso |
| :--- | :--- | :--- |
| ESP-IDF | La indicada en 5.4 | Framework y herramientas de compilación |
| FreeRTOS | Incluida en ESP-IDF | Tareas y espera interrumpible |
| ESP-MQTT | Incluida en ESP-IDF | Conexión con ThingsBoard |
| NimBLE | Incluida en ESP-IDF | Servicio Bluetooth LE |
| `esp_https_ota` y Mbed TLS | Incluidas en ESP-IDF | Descarga del firmware por HTTPS |
| cJSON | Incluida en ESP-IDF | Mensajes y configuración en JSON |
| ThingsBoard Cloud | **RELLENAR** | Paneles, reglas, alarmas y paquetes OTA |
| nRF Connect for Mobile | **RELLENAR** | Configuración por Bluetooth desde el móvil |

### 11.3. Compilación y pruebas

Antes de compilar, se ponen la Wi-Fi y el token de ThingsBoard en [config.h](main/config.h).

```sh
idf.py set-target esp32
idf.py build
idf.py -p PUERTO flash monitor
sh tests/run.sh    # lógica de riesgo y avisos, sin necesidad de placa
```
