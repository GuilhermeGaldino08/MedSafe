#include "conectividade_aws.h"
#include "alarme.h"

// ===== CONFIGURAÇÃO DO PORTAL CATIVO (MODO ACESS POINT) =====
const uint8_t QNT_FALHAS_ABRIR_PORTAL = 3;
const uint32_t TEMPO_PORTAL_SEG = 120;

const uint32_t INTERVALO_ENVIO_MS = 5000;

// ===== RELOGIO =====
#define FUSO_HORARIO_LOCAL "<-03>3"
#define SERVIDOR_NTP_1 "pool.ntp.org"
#define SERVIDOR_NTP_2 "time.google.com"
const time_t TIMESTAMP_MINIMO = 1767225600; //* 1.767.225.600 | 01/01/2026 às 00:00

// ===== TÓPICOS GLOBAIS =====
const char *TOPICO_PUB[] = {
    BASE_TOPICO "/telemetria", //* Indice 0 -> Envia dados da telemetria
    BASE_TOPICO "/resposta",   //* Indice 1 -> Confirma o comando
};

const char *TOPICO_SUB[] = {
    BASE_TOPICO "/comando", //* Indice 0 -> Recebe o comando
};

ConfigTopicos topicos = {TOPICO_PUB, 2, TOPICO_SUB, 1};

bool statusWifi = false;
bool statusMqtt = false;

// ===== CONFIGURAÇÕES DE HARDWARE =====
const int PINO_BOOT = 0;
const uint32_t TEMPO_BOTAO_ABRIR_PORTAL_MS = 3000;

//* Inicia conxão com AWS e envia mensagens de callback para a Serial
void iniciarConexao()
{
  pinMode(PINO_BOOT, INPUT_PULLUP);

  conectividade.definirPortalAutomatico(true, NOME_PORTAL, SENHA_PORTAL, QNT_FALHAS_ABRIR_PORTAL);

  conectividade.registrarCallbackPortalSalvo(aoSalvarPortal);
  conectividade.registrarCallbackWiFiConectado(aoConectarWiFi);
  conectividade.registrarCallbackWiFiDesconectado(aoDesconectarWiFi);
  conectividade.registrarCallbackMQTTConectado(aoConectarMQTT);
  conectividade.registrarCallbackMQTTDesconectado(aoDesconectarMQTT);

  conectividade.configurarStatus(BASE_TOPICO, "/status");
  conectividade.registrarCallbackMensagem(aoReceberMensagemMQTT);

  ConfigAWS confAWS = {BROKER,
                       PORTA_BROKER,
                       CLIENT_ID,
                       CERT_CA,
                       CERT_DISPOSITIVO,
                       CERT_CHAVE};

  conectividade.beginAWS(WIFI_SALVO, confAWS, topicos);
}

void atualizarConexao()
{
  conectividade.update();
  verificarBotao();
}

void aoSalvarPortal(const String &ssid)
{
  Serial.printf("Rede selecionada: %s\n\r", ssid.c_str());
}

void aoConectarWiFi()
{
  Serial.printf("Conectado a %s - IP %s\n\r", conectividade.ssidAtual().c_str(), WiFi.localIP().toString().c_str());
  configTzTime(FUSO_HORARIO_LOCAL, SERVIDOR_NTP_1, SERVIDOR_NTP_2);
  statusWifi = true;
}

void aoDesconectarWiFi()
{
  Serial.printf("WiFi desconectado - tentando reconectar. \n\r");
  statusWifi = false;
}

void aoConectarMQTT()
{
  Serial.printf("Conectado ao Broker %s:%d como %s\n\r", BROKER, PORTA_BROKER, CLIENT_ID);
  statusMqtt = true;
}

void aoDesconectarMQTT()
{
  Serial.printf("Broker desconectado - as mensagens vão ser salvas em fila\n\r");
  statusMqtt = false;
}

//* Faz o tratamento das informações recebidas pela AWS via MQTT
void aoReceberMensagemMQTT(const char *topico, const String &mensagem)
{
  Serial.printf("Recebido em %s: %s\n\r", topico, mensagem.c_str());

  JsonDocument doc;
  DeserializationError erro = deserializeJson(doc, mensagem);

  if (erro)
  {
    Serial.printf("Erro ao ler JSON recebido: %s\n\r", erro.c_str());
    return;
  }

  //* Comando remoto para intervalo de alarme
  if (doc["intervalo_horas"].is<int>())
  {
    int horas = doc["intervalo_horas"];
    definirIntervaloAlarmeRemoto(horas);

    JsonDocument resp;
    resp["dispositivo"] = CLIENT_ID;
    resp["timestamp"] = (uint32_t)tempoAgora_posix();
    resp["comando"] = "intervalo_horas";
    resp["valor"] = horas;
    resp["status"] = "agendado";

    String payloadResp;
    serializeJson(resp, payloadResp);
    conectividade.publicar(1, payloadResp);

    Serial.printf("Resposta enviada: %s\n\r", payloadResp.c_str());
  }

  if (doc["intervalo_segundos"].is<int>())
  {
    int seg = doc["intervalo_segundos"];
    definirIntervaloAlarmeSegundos(seg);

    JsonDocument resp;
    resp["dispositivo"] = CLIENT_ID;
    resp["timestamp"] = (uint32_t)tempoAgora_posix();
    resp["comando"] = "intervalo_segundos";
    resp["valor"] = seg;
    resp["status"] = "agendado";

    String payloadResp;
    serializeJson(resp, payloadResp);
    conectividade.publicar(1, payloadResp);
    Serial.printf("Resposta enviada: %s\n\r", payloadResp.c_str());
  }
}

void enviarTelemetria(float tempInterna, float umidInterna, bool tampaAberta,
                      float tempExterna, float umidExterna, const String &statusAlerta)
{
  static uint16_t sequencia = 0;

  uint32_t timestamp = (uint32_t)tempoAgora_posix();
  if (timestamp == 0)
    return;

  JsonDocument doc;
  doc["dispositivo"] = CLIENT_ID;
  doc["timestamp"] = timestamp;
  doc["seq"] = sequencia++;
  doc["rssi"] = WiFi.RSSI(); //* Potencia do WiFi do esp

  //* Dados dos sensores e da API
  doc["temp_interna"] = tempInterna;
  doc["umid_interna"] = umidInterna;
  doc["tampa_aberta"] = tampaAberta;
  doc["temp_externa"] = tempExterna;
  doc["umid_externa"] = umidExterna;
  doc["alerta_ativo"] = (statusAlerta != "OK");
  doc["status_alerta"] = statusAlerta;

  String Json;
  serializeJson(doc, Json);

  bool enviouMsg = conectividade.publicar(0, Json);

  Serial.printf("Telemetria %s: %s\n\r", enviouMsg ? "enviada" : "Na fila", Json.c_str());
}

time_t tempoAgora_posix()
{
  time_t agora = time(nullptr);

  if (agora < TIMESTAMP_MINIMO)
    return 0;

  return agora;
}

void verificarBotao()
{
  static uint32_t tempoInicioAperto_ms = 0;

  bool estadoBotao = digitalRead(PINO_BOOT);

  if (estadoBotao == HIGH)
  {
    tempoInicioAperto_ms = 0;
    return;
  }

  if (tempoInicioAperto_ms == 0)
  {
    tempoInicioAperto_ms = millis();
  }

  uint32_t duracaoAperto = millis() - tempoInicioAperto_ms;
  if (duracaoAperto < TEMPO_BOTAO_ABRIR_PORTAL_MS)
    return;

  if (conectividade.portalAtivo())
    return;

  conectividade.iniciarPortalConfiguracao(NOME_PORTAL, SENHA_PORTAL, TEMPO_PORTAL_SEG);
}

bool wifiConectado()
{
  return statusWifi;
}

bool mqttConectado()
{
  return statusMqtt;
}