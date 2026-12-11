# MedSafe — Caixa Inteligente de Medicamentos (IoT)

Sistema IoT desenvolvido com **ESP32**, sensores ambientais, **APIs externas** e **AWS IoT Core + Amazon DynamoDB** para monitorar o armazenamento de medicamentos em temperatura ambiente, emitir alertas locais e registrar telemetria em nuvem.

Projeto desenvolvido na **Escola Senai Paulo Antônio Skaf** (São Paulo – 2026).

---

## Índice

- [Sobre o Projeto](#sobre-o-projeto)
- [Arquitetura do Sistema](#arquitetura-do-sistema)
- [Funcionalidades e Regras de Alerta](#funcionalidades-e-regras-de-alerta)
- [Hardware e Pinagem (ESP32)](#hardware-e-pinagem-esp32)
- [Telas do Display LCD 20x4](#telas-do-display-lcd-20x4)
- [Estrutura do Projeto](#estrutura-do-projeto)
- [Como Configurar e Rodar](#como-configurar-e-rodar)
- [Tópicos MQTT e Payloads](#tópicos-mqtt-e-payloads)
- [Evidências (Prints e Vídeo)](#evidências-prints-e-vídeo)
- [Integrantes](#integrantes)

---

## Sobre o Projeto

Muitos pacientes armazenam medicamentos de uso contínuo em locais sujeitos ao calor e à umidade sem perceber quando o ambiente sai da faixa recomendada. O **MedSafe** resolve esse problema com uma caixa organizadora que:

- Monitora continuamente **temperatura e umidade internas** e **abertura da tampa**;
- Monitora o **clima externo em tempo real**;
- Permite operação completa no local com **apenas 2 botões** e **display LCD 20x4**;
- Envia telemetria para a **AWS IoT Core** com gravação no **Amazon DynamoDB** e aceita comandos remotos para ajuste de horários de medicação.

---

## Arquitetura do Sistema

```text
Sensores (DHT22 + Tampa) ──┐
Botões (Cima / Baixo)    ──┼──> [ESP32] ──> [LCD 20x4 + LEDs + Buzzer]
APIs (Open-Meteo / Time) ──┘       │
                                   │ MQTT (Porta 8883)
                                   ▼
                           [AWS IoT Core] ──> [IoT Rule] ──> [Amazon DynamoDB]
                                   │
                                   └──> Tópico /comando (ajuste remoto de doses)
```

---

## Funcionalidades e Regras de Alerta

- **Monitoramento Ambiental:** Faixa ideal de temperatura interna entre **15 °C e 30 °C** e umidade relativa abaixo de **70%**.
- **Detecção de Tampa Aberta:** Dispara alerta caso a tampa permaneça aberta por mais de **60 segundos**.
- **Lembrete de Medicação:**
  - Intervalos padrão selecionáveis localmente no botão cima: **6h, 8h, 12h ou 24h** (padrão inicial: 8h).
  - Intervalos personalizados ou de exceção configuráveis remotamente via AWS (`/comando`).
- **Sinalização Local:**
  - **LED Verde aceso:** condições normais (`OK`).
  - **LED Vermelho piscando (500 ms) + Buzzer (2700 Hz):** alerta ativo.
  - **Botão Baixo:** silencia o buzzer e confirma a dose tomada, reiniciando o ciclo.
- **Tolerância a Falhas:** Em caso de queda do Wi-Fi, APIs indisponíveis ou desconexão do DHT22, o monitoramento local continua funcionando sem travar e exibe o aviso no LCD.
- **Conectividade e Portal Cativo:** Wi-Fi e MQTT não-bloqueantes via `ConectividadeESP32`, com fila offline de mensagens. O Portal Cativo abre automaticamente após 3 falhas de conexão ou ao segurar o botão `BOOT` (GPIO `0`) por **3 segundos**.

| `status_alerta` | Condição de Disparo |
| :--- | :--- |
| `OK` | Condições dentro da faixa segura |
| `TEMP_BAIXA` | Temperatura interna < 15 °C |
| `TEMP_ALTA` | Temperatura interna > 30 °C |
| `UMID_ALTA` | Umidade interna ≥ 70% |
| `TAMPA_ABERTA` | Tampa aberta por mais de 60 segundos |
| `ALERTA_PREVENTIVO` | Temperatura externa > 30 °C e interna ≥ 24 °C |
| `HORA_DOSE` | Horário programado da medicação atingido |

---

## Hardware e Pinagem (ESP32)

| Componente | Função | GPIO |
| :--- | :--- | :---: |
| **Sensor DHT22** | Temperatura e umidade internas | `17` |
| **Sensor Magnético (Reed Switch)** | Detecção de abertura da tampa | `10` |
| **Botão Cima** | Clique: troca tela · Segurar: altera intervalo (6h/8h/12h/24h) | `12` |
| **Botão Baixo** | Silencia o buzzer e confirma dose tomada | `11` |
| **LED Verde** | Indicação de condições adequadas | `13` |
| **LED Vermelho** | Indicação de alerta (piscando) | `14` |
| **Buzzer** | Alarme sonoro (2700 Hz) | `18` |
| **Display LCD 20x4 (I2C)** | Interface de visualização | `0x27` |
| **Botão BOOT** | Segurar 3s para abrir o Portal Cativo | `0` |

---

## Telas do Display LCD 20x4

O botão cima alterna entre **6 telas** informativas:

| Tela | Título | Conteúdo Exibido |
| :---: | :--- | :--- |
| `0` | **Alarme de Dose** | Intervalo ativo (`Local` ou `AWS`) e contagem regressiva (ou `HORA DO REMEDIO!`) |
| `1` | **Data e Horário** | Data (`DD/MM/AAAA`) e hora oficial (`HH:MM:SS`) via API `time.now` |
| `2` | **Clima Externo** | Temperatura e umidade externas (São Caetano do Sul) via API **Open-Meteo** |
| `3` | **Clima Interno** | Temperatura e umidade lidas pelo **DHT22** (ou aviso de falha na leitura) |
| `4` | **Status da Tampa** | Estado da tampa e contagem regressiva de 60s até o disparo do alerta |
| `5` | **Status da Rede** | Estado atual do **Wi-Fi**, **AWS IoT Core (MQTT)** e **APIs externas** |

---

## Estrutura do Projeto

```text
MedSafe/
├── platformio.ini          <- board_build.filesystem = littlefs
├── REQUISITOS.md           <- levantamento de requisitos e matriz de rastreabilidade
├── .gitignore              <- bloqueia confidencial.h e data/certs/
├── data/
│   └── certs/
│       ├── AmazonRootCA1.pem
│       ├── dispositivo.crt
│       └── private.key     <- NUNCA versionado no GitHub
├── include/
│   ├── confidencial.h      <- credenciais e endpoint AWS (NUNCA versionado)
│   ├── alarme.h
│   ├── alertas.h
│   ├── api_clima.h
│   ├── api_horario.h
│   ├── conectividade_aws.h
│   ├── dht22.h
│   ├── lcd.h
│   └── tampa.h
└── src/
    ├── main.cpp
    ├── alarme.cpp
    ├── alertas.cpp
    ├── api_clima.cpp
    ├── api_horario.cpp
    ├── conectividade_aws.cpp
    ├── dht22.cpp
    ├── lcd.cpp
    └── tampa.cpp
```

---

## Como Configurar e Rodar

### 1. Pré-requisitos
- **VS Code** com a extensão **PlatformIO IDE** (`board_build.filesystem = littlefs` no `platformio.ini`).
- Conta **AWS** com **AWS IoT Core** (Thing, Certificate, Policy e IoT Rule) e tabela no **Amazon DynamoDB** configurados.

### 2. Certificados e Credenciais
1. Coloque os certificados baixados do AWS IoT Core dentro de `data/certs/`:
   - `AmazonRootCA1.pem`
   - `dispositivo.crt`
   - `private.key`
2. Preencha o arquivo `include/confidencial.h` com seu endpoint do AWS IoT Core (`BROKER`), `CLIENT_ID`, `BASE_TOPICO` e configurações do Portal Cativo.
3. Confirme que `include/confidencial.h` e `data/certs/` estão no `.gitignore` antes de qualquer commit.

> **Atenção:** Nunca suba `include/confidencial.h` nem os arquivos `.key`, `.crt` ou `.pem` de `data/certs/` para o GitHub.

### 3. Upload para o ESP32
1. Envie os certificados para a memória flash (LittleFS).
2. Compile e grave o firmware na placa.
3. Acompanhe o diagnóstico pelo **Serial Monitor**.
4. Na primeira inicialização (ou segurando `BOOT` por 3s), conecte-se ao Wi-Fi do Portal Cativo para salvar sua rede local.

---

## Tópicos MQTT e Payloads

### Telemetria (`<BASE_TOPICO>/telemetria`)
Publicada a cada 5 segundos após a sincronização do relógio NTP:

```json
{
  "dispositivo": "esp32-MedSafe",
  "timestamp": 1765450000,
  "seq": 12,
  "rssi": -58,
  "temp_interna": 24.5,
  "umid_interna": 58.0,
  "tampa_aberta": false,
  "temp_externa": 27.2,
  "umid_externa": 62.0,
  "alerta_ativo": false,
  "status_alerta": "OK"
}
```

### Comandos Remotos (`<BASE_TOPICO>/comando` e `<BASE_TOPICO>/resposta`)
Ajuste remoto do intervalo de medicação (1h a 48h) ou em segundos para testes:

```json
{ "intervalo_horas": 2 }
```
```json
{ "intervalo_segundos": 15 }
```

Confirmação publicada automaticamente em `<BASE_TOPICO>/resposta`:

```json
{
  "dispositivo": "esp32-MedSafe",
  "timestamp": 1765450010,
  "comando": "intervalo_horas",
  "valor": 2,
  "status": "agendado"
}
```

---

## Evidências (Prints e Vídeo)

- **Prototipagem / Caixa 3D e Circuito:** *(adicionar foto da montagem física)*
- **Display LCD 20x4 em funcionamento:** *(adicionar foto das telas)*
- **AWS IoT Core (MQTT Test Client):** *(adicionar print recebendo a telemetria)*
- **Amazon DynamoDB:** *(adicionar print da tabela com os registros gravados)*
- **Vídeo de Demonstração (até 3 min):** *(inserir link do vídeo)*

---

## Integrantes

- **Arthur Quintella**
- **Caio Henrique Oliveira**
- **Giselly Gomes**
- **Guilherme Galdino**
- **Pietro**
