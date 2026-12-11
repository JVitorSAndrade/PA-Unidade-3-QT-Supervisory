# Monitor MQTT - Traçador de Gráficos (PA Unidade 3)

Aplicação desktop em C++ e Qt 6 para conexão a um Broker MQTT, assinatura de tópico IoT em formato JSON e plotagem em tempo real das **20 amostras mais recentes** de **temperatura (°C)** e **luminosidade (%)** em dois gráficos distintos com `Qt6::Charts`.

> **Atenção antes da entrega no SIGAA:** preencha os nomes dos integrantes nos comentários no topo de `main.cpp` e `mainwindow.cpp`.

## Estrutura do Projeto

- `CMakeLists.txt`: configuração CMake para Qt 6 (`Core`, `Widgets`, `Charts`) e Eclipse Paho MQTT C/C++ compilados estaticamente.
- `main.cpp`: ponto de entrada da aplicação.
- `mqttclient.h` / `mqttclient.cpp`: cliente MQTT assíncrono (`MqttClient` + `QThread`), com conexão configurável, `clientId` único e tratamento de erros/desconexões.
- `sensordata.h` / `sensordata.cpp`: parser JSON (`device`, `temperature`, `luminosity_raw`, `luminosity_percent`, `timestamp`) e buffers independentes de até 20 amostras por série.
- `mainwindow.h` / `mainwindow.cpp` / `mainwindow.ui`: interface gráfica com controles de conexão, indicador de estado, contagem/última amostra, log e dois gráficos (`QChartView`).
- `certs/mosquitto.org.crt`: certificado CA do broker Mosquitto (para uso opcional com TLS).
- `external/paho.mqtt.cpp/`: código-fonte do Eclipse Paho MQTT C++ (com submódulo `externals/paho.mqtt.c`).

## Pré-requisitos (Windows)

- **Qt 6.11.1 (MinGW 64-bit)** com o módulo **Qt Charts** instalado.
- **MinGW 13.1.0 64-bit**, **CMake** e **Ninja** (inclusos no instalador do Qt).
- Opcional (somente se for ativar TLS com `-DMQTT_ENABLE_SSL=ON`): **OpenSSL compatível com MinGW 64-bit**. Na configuração padrão (`MQTT_ENABLE_SSL=OFF`, porta `1883`), **não é necessário OpenSSL**.

Caso o diretório `external/paho.mqtt.cpp` esteja vazio (por exemplo, ao clonar apenas o repositório sem submódulos), execute:

```bash
git submodule update --init --recursive
```

## Como Compilar e Executar no Qt Creator

1. Abra o **Qt Creator** e selecione **File -> Open File or Project...** apontando para `CMakeLists.txt`.
2. Selecione o kit **Desktop Qt 6.11.1 MinGW 64-bit**.
3. Aguarde a configuração do CMake (por padrão, `PAHO_BUILD_STATIC=ON` e `MQTT_ENABLE_SSL=OFF`).
4. Clique em **Build** (Ctrl+B) e depois em **Run** (Ctrl+R).

## Como Compilar via Linha de Comando (PowerShell)

```powershell
$env:PATH = "C:\Qt\6.11.1\mingw_64\bin;C:\Qt\Tools\mingw1310_64\bin;C:\Qt\Tools\Ninja;C:\Qt\Tools\CMake_64\bin;$env:PATH"
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="C:/Qt/6.11.1/mingw_64"
cmake --build build --parallel
```

Para executar a partir do terminal (com as DLLs do Qt no `PATH`):

```powershell
.\build\qtMQTT.exe
```

## Formato JSON Esperado

Topico padrão inicial: `dca3303-ufrn/esp32-01/sensor_data`

```json
{
  "device": "esp32-01",
  "temperature": 26.45,
  "luminosity_raw": 1820,
  "luminosity_percent": 44,
  "timestamp": "2026-12-10T23:15:00"
}
```

Se `timestamp` estiver ausente ou em formato inválido, a aplicação utiliza o instante local de recepção da mensagem.
