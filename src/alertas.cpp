#include "alertas.h"
#include "dht22.h"
#include "tampa.h"
#include "api_clima.h"
#include "alarme.h"

const uint8_t PINO_LED_VERDE = 13;
const uint8_t PINO_LED_VERMELHO = 14;
const uint8_t PINO_BUZZER = 18;

bool alertaAtivo = false;
bool buzzerSilenciado = false;
String motivoAlerta = "OK";

uint32_t ultimoPisca_ms = 0;
bool estadoPisca = false;
const uint32_t INTERVALO_PISCA_MS = 500;

void iniciarAlertas()
{
    pinMode(PINO_LED_VERDE, OUTPUT);
    pinMode(PINO_LED_VERMELHO, OUTPUT);
    //pinMode(PINO_BUZZER, OUTPUT);

    digitalWrite(PINO_LED_VERDE, HIGH);
    digitalWrite(PINO_LED_VERMELHO, LOW);
    noTone(PINO_BUZZER);

    Serial.printf("Sistema de Alertas (LEDs e Buzzer) iniciado\n\r");
}

void silenciarAlarmeSonoro()
{
    if (alertaAtivo && !buzzerSilenciado)
    {
        buzzerSilenciado = true;
        noTone(PINO_BUZZER);
        Serial.printf("Alarme sonoro silenciado pelo usuario (RF07)\n\r");
    }
}
 //* Verifica as temperaturas e as umidades constantemente para gerar os alertas
void atualizarAlertas()
{
    float tempInt = obterTemperaturaInterna();
    float umidInt = obterUmidadeInterna();
    bool sensorOk = DhtEstaFuncionando();

    float tempExt = obterTemperaturaExterna();
    bool tampaCritica = AlertaTampaEstaAberta();

    bool anomaliaDetectada = false;
    String novoMotivo = "OK";

    if (sensorOk && (tempInt < 15.0f || tempInt > 30.0f))
    {
        anomaliaDetectada = true;
        novoMotivo = (tempInt > 30.0f) ? "TEMP_ALTA" : "TEMP_BAIXA";
    }

    else if (sensorOk && umidInt >= 70.0f)
    {
        anomaliaDetectada = true;
        novoMotivo = "UMID_ALTA";
    }

    else if (tampaCritica)
    {
        anomaliaDetectada = true;
        novoMotivo = "TAMPA_ABERTA";
    }

    else if (sensorOk && tempExt > 30.0f && tempInt >= 24.0f)
    {
        anomaliaDetectada = true;
        novoMotivo = "ALERTA_PREVENTIVO";
    }

    else if (AlarmeDoseEstaAtivo())
    {
        anomaliaDetectada = true;
        novoMotivo = "HORA_DOSE";
    }

    if (novoMotivo != motivoAlerta)
    {
        motivoAlerta = novoMotivo;
        if (anomaliaDetectada)
        {
            buzzerSilenciado = false; 
            Serial.printf("ALERTA DISPARADO: %s\n\r", motivoAlerta.c_str());
        }
        else
        {
            Serial.printf("Condicoes normalizadas (OK)\n\r");
        }
    }

    alertaAtivo = anomaliaDetectada;

    // ===== CONTROLE FÍSICO DOS LEDS E BUZZER =====
    if (!alertaAtivo)
    {
        digitalWrite(PINO_LED_VERDE, HIGH);
        digitalWrite(PINO_LED_VERMELHO, LOW);
        noTone(PINO_BUZZER);
        buzzerSilenciado = false;
    }
    else
    {
        digitalWrite(PINO_LED_VERDE, LOW);

        if (millis() - ultimoPisca_ms >= INTERVALO_PISCA_MS)
        {
            ultimoPisca_ms = millis();
            estadoPisca = !estadoPisca;

            digitalWrite(PINO_LED_VERMELHO, estadoPisca ? HIGH : LOW);

            if (!buzzerSilenciado)
            {
                tone(PINO_BUZZER, estadoPisca ? 2700 : 0);
            }
            else
            {
                noTone(PINO_BUZZER);
            }
        }
    }
}

bool AlertaEstaAtivo()
{
    return alertaAtivo;
}

String obterStatusAlerta()
{
    return motivoAlerta;
}