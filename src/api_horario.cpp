#include "api_horario.h"
#include "conectividade_aws.h"
#include "lcd.h"
#include <HTTPClient.h>
#include <ArduinoJson.h>

bool apiHorarioFuncionando = false;
int horaAtual = 0;
int minutoAtual = 0;
int segundoAtual = 0;
unsigned long ultimoSegundo = 0;

String horario;
String data;

void iniciarApiHorario()
{
    if (!wifiConectado())
    {
        apiHorarioFuncionando = false;
        return;
    }

    HTTPClient http;
    String url = "https://time.now/developer/api/time?timezone=America%2FSao_Paulo"; //* Pré-definido para São Caetano do Sul

    http.setTimeout(3000); //* Tempo maximo para a API enviar a resposta
    http.begin(url);
    int codigoHTTP = http.GET();

    if (codigoHTTP == 200)
    {
        apiHorarioFuncionando = true;
        String resposta = http.getString();

        JsonDocument doc;
        JsonDocument filtroHora;

        filtroHora["datetime"] = true;

        DeserializationError erro = deserializeJson(doc, resposta,
                                                    DeserializationOption::Filter(filtroHora));

        //* Gerencia as posições dos caracteres da data na API
        String dataHora = doc["datetime"].as<String>();
        data = dataHora.substring(8, 10) + "/";
        data += dataHora.substring(5, 7) + "/";
        data += dataHora.substring(0, 4);

        //* Gerencia as posições dos caracteres da hora na API
        horaAtual = dataHora.substring(11, 13).toInt();
        minutoAtual = dataHora.substring(14, 16).toInt();
        segundoAtual = dataHora.substring(17, 19).toInt();

        horario = dataHora.substring(11, 19);

        ultimoSegundo = millis();

        Serial.printf("Data: %s", data.c_str());
        Serial.printf("Horario: %s", horario.c_str());
    }

    else
    {
        Serial.printf("Falha HTTP %d ao consultar a Api\n\r", codigoHTTP);
    }

    http.end();
}

void atualizarApiHorario()
{
    static unsigned long tempoAnterior = 0;
    const unsigned long intervalo = 60000;

    if (!apiHorarioFuncionando || millis() - tempoAnterior >= intervalo)
    {
        iniciarApiHorario();
        if (apiHorarioFuncionando)
        {
            tempoAnterior = millis();
        }
    }
}

void atualizarSegundos()
{
    if (!apiHorarioFuncionando)
        return;

    while (millis() - ultimoSegundo >= 1000)
    {

        ultimoSegundo += 1000;

        segundoAtual++;

        if (segundoAtual >= 60)
        {

            segundoAtual = 0;
            minutoAtual++;

            if (minutoAtual >= 60)
            {

                minutoAtual = 0;
                horaAtual++;

                if (horaAtual >= 24)
                {
                    horaAtual = 0;
                }
            }
        }

        char horaFormatada[9];

        //* Formata o texto e salva dentro de um array
        snprintf(
            horaFormatada,
            sizeof(horaFormatada),
            "%02d:%02d:%02d",
            horaAtual,
            minutoAtual,
            segundoAtual);

        horario = String(horaFormatada);
    }
}

void telaHorario(bool forcarDesenho)
{
    static int ultimoSegundoDesenhado = -1;

    if (forcarDesenho)
    {
        lcd.setCursor(0, 1);
        lcd.printf("Data: %s", data.c_str());
        ultimoSegundoDesenhado = -1;
    }

    if (segundoAtual != ultimoSegundoDesenhado)
    {
        ultimoSegundoDesenhado = segundoAtual;
        lcd.setCursor(0, 2);
        lcd.printf("Horario: %02d:%02d:%02d", horaAtual, minutoAtual, segundoAtual);
    }
}

bool ApiHorarioEstaFuncionando()
{
    return apiHorarioFuncionando;
}