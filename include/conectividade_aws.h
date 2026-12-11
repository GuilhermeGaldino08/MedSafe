#ifndef CONECTIVIDADE_AWS_H
#define CONECTIVIDADE_AWS_H

#include <Arduino.h>
#include <ConectividadeESP32.h>
#include <ArduinoJson.h>
#include <time.h>
#include <PubSubClient.h>
#include "confidencial.h"

void iniciarConexao();
void atualizarConexao();
void aoSalvarPortal(const String &ssid);
void aoConectarWiFi();
void aoDesconectarWiFi();
void verificarBotao();
void aoConectarMQTT();
void aoDesconectarMQTT();
void aoReceberMensagemMQTT(const char *topico, const String &mensagem);
void enviarTelemetria(float tempInterna, float umidInterna, bool tampaAberta,
                      float tempExterna, float umidExterna, const String &statusAlerta);
time_t tempoAgora_posix();

bool wifiConectado();
bool mqttConectado();

#endif