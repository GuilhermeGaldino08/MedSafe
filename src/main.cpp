#include <Arduino.h>
#include <Botao.h>
#include "lcd.h"
#include "conectividade_aws.h"
#include "api_clima.h"
#include "api_horario.h"
#include "dht22.h"
#include "tampa.h"
#include "alertas.h"
#include "alarme.h"

void trocarTela(bool forcarDesenho);

Botao btnCima(12);
Botao btnBaixo(11);
uint8_t contadorTela = 0;

void setup()
{
    Serial.begin(115200);
    iniciarLcd();

    btnCima.iniciar();
    btnBaixo.iniciar();

    iniciarConexao();
    inciarApiClima();
    iniciarApiHorario();
    iniciarSensorDHT();
    iniciarSensorTampa();
    iniciarAlertas();
    iniciarAlarme();

    lcd.clear();
    trocarTela(true);
}

void loop()
{
    btnCima.atualizar();
    btnBaixo.atualizar();

    bool telaMudou = false;

    if (btnCima.pressionou())
    {
        contadorTela = (contadorTela >= 5) ? 0 : contadorTela + 1;
        lcd.clear();
        telaMudou = true;
    }

    if (btnCima.segurou())
    {
        alternarIntervaloPadraoAlarme();
        contadorTela = 0;
        lcd.clear();
        telaMudou = true;
    }

    if (btnBaixo.clicou())
    {
        silenciarAlarmeSonoro();
        confirmarDoseTomada();
        telaMudou = true;
    }

    lerSensorDHT();
    atualizarSensorTampa();
    atualizarAlertas();
    atualizarAlarme();

    atualizarSegundos();
    atualizarConexao();
    atualizarApiClima();
    atualizarApiHorario();

    trocarTela(telaMudou);

    static uint32_t ultimoEnvioAws_ms = 0;

    if (millis() - ultimoEnvioAws_ms >= 5000) //* Envia a cada 5 segundos
    {
        ultimoEnvioAws_ms = millis();

        enviarTelemetria(
            obterTemperaturaInterna(),
            obterUmidadeInterna(),
            TampaEstaAberta(),
            obterTemperaturaExterna(),
            obterUmidadeExterna(),
            obterStatusAlerta());
    }
}

void trocarTela(bool forcarDesenho)
{
    switch (contadorTela)
    {
    case 0:
        telaAlarme(forcarDesenho);
        break;

    case 1:
        telaHorario(forcarDesenho);
        break;

    case 2:
        telaClima(forcarDesenho);
        break;

    case 3:
        telaDHT(forcarDesenho);
        break;

    case 4:
        telaTampa(forcarDesenho);
        break;
    case 5:
        telaStatusConexao(forcarDesenho);
        break;
    }
}
