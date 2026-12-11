#include "api_clima.h"
#include "conectividade_aws.h"
#include "lcd.h"
#include <HTTPClient.h>
#include <ArduinoJson.h>

const uint32_t INTERVALO_API_MS = 300000; //* 5 Minutos
float tempExternaAtual = 0.0f;
float umidExternaAtual = 0.0f;
bool primeiraConsultaFeita = false;
uint32_t ultimaConsultaApi_ms = 0;
bool apiFuncionando = false;

void consultarOpenMeteo()
{
    if (!wifiConectado())
    {
        apiFuncionando = false;
        return;
    }

    HTTPClient http;
    String url = "https://api.open-meteo.com/v1/forecast?latitude=-23.6226&longitude=-46.5489&current=temperature_2m,relative_humidity_2m";

    http.setTimeout(3000); //* Definir o tempo maximo para a vinda da resposta
    http.begin(url);
    int codigoHTTP = http.GET();

    if (codigoHTTP == 200)
    {
        String resposta = http.getString();

        JsonDocument doc;
        DeserializationError erro = deserializeJson(doc, resposta);

        if (!erro && doc["current"]["temperature_2m"].is<float>())
        {
            tempExternaAtual = doc["current"]["temperature_2m"];
            umidExternaAtual = doc["current"]["relative_humidity_2m"];

            apiFuncionando = true;
            Serial.printf("Temperatura e umidade externa: %.1fC | %.0f%%\n\r", tempExternaAtual, umidExternaAtual);
        }
    }
    else
    {
        Serial.printf("Falha HTTP %d ao consultar a Api\n\r", codigoHTTP);
    }

    http.end();
}

void inciarApiClima()
{
    Serial.printf("Modulo Open-Meteo pronto\n\r");
}

//* Realiza novas requisições a cada 5 minutos
void atualizarApiClima()
{
    if (!wifiConectado())
    {
        apiFuncionando = false;
        return;
    }

    if (!primeiraConsultaFeita || (millis() - ultimaConsultaApi_ms >= INTERVALO_API_MS))
    {
        ultimaConsultaApi_ms = millis();
        primeiraConsultaFeita = true;
        consultarOpenMeteo();
    }
}

float obterTemperaturaExterna()
{
    return tempExternaAtual;
}

float obterUmidadeExterna()
{
    return umidExternaAtual;
}

void telaClima(bool forcarDesenho)
{
    static float ultimaTempDesenhada = -999.0f;
    static float ultimaUmidDesenhada = -999.0f;

    if (forcarDesenho || 
        abs(tempExternaAtual - ultimaTempDesenhada) >= 0.1f || 
        abs(umidExternaAtual - ultimaUmidDesenhada) >= 1.0f) //* abs = calculo matemático que remove os sinais negativos e verifica se houve mudança discrepante na temperatura
    {
        ultimaTempDesenhada = tempExternaAtual;
        ultimaUmidDesenhada = umidExternaAtual;

        lcd.setCursor(0, 1);
        lcd.printf("Temp Externa: %.1fC  ", tempExternaAtual); 
        
        lcd.setCursor(0, 2);
        lcd.printf("Umid Externa: %.0f%%   ", umidExternaAtual);
    }
}

bool ApiClimaEstaFuncionando()
{
    return apiFuncionando;
}