#include "tampa.h"
#include "lcd.h"
#include <Botao.h>

Botao btnSensorTampa(10);

bool tampaAberta = false;
bool alertaTampaAberta = false;
uint32_t tempoAberturaTampa_ms = 0;

const uint32_t TEMPO_MAX_TAMPA_ABERTA_MS = 60000; //* 60 segundos

void iniciarSensorTampa()
{
    btnSensorTampa.iniciar();
    Serial.printf("Sensor da tampa iniciado\n\r");
}

//* Verifica o status da tampa da caixa
void atualizarSensorTampa()
{
    btnSensorTampa.atualizar();

    if (btnSensorTampa.pressionou())
    {
        tampaAberta = false;
        alertaTampaAberta = false;
        tempoAberturaTampa_ms = 0;
        Serial.printf("Caixa fechada\n\r");
    }

    if (btnSensorTampa.soltou())
    {
        tampaAberta = true;
        tempoAberturaTampa_ms = millis();
        Serial.printf("Caixa aberta\n\r");
    }

    if (tampaAberta && !alertaTampaAberta)
    {
        if (millis() - tempoAberturaTampa_ms >= TEMPO_MAX_TAMPA_ABERTA_MS)
        {
            alertaTampaAberta = true;
            Serial.printf("Caixa aberta por mais de 60 segundos!\n\r");
        }
    }
}

bool TampaEstaAberta()
{
    return tampaAberta;
}

bool AlertaTampaEstaAberta()
{
    return alertaTampaAberta;
}

void telaTampa(bool forcarDesenho)
{
    static bool ultimoEstadoTampa = false;
    static int ultimoSegundoRestante = -1;

    int segundosRestantes = 0;
    if (tampaAberta && !alertaTampaAberta)
    {
        uint32_t decorrido = millis() - tempoAberturaTampa_ms;
        if (decorrido < TEMPO_MAX_TAMPA_ABERTA_MS)
        {
            segundosRestantes = (TEMPO_MAX_TAMPA_ABERTA_MS - decorrido) / 1000;
        }
    }

    if (forcarDesenho ||
        tampaAberta != ultimoEstadoTampa ||
        (tampaAberta && segundosRestantes != ultimoSegundoRestante))
    {
        ultimoEstadoTampa = tampaAberta;
        ultimoSegundoRestante = segundosRestantes;

        lcd.setCursor(0, 1);
        if (tampaAberta)
        {
            lcd.print("Tampa: ABERTA!      ");

            lcd.setCursor(0, 2);
            if (alertaTampaAberta)
            {
                lcd.print("ALERTA: FECHE AGORA!");
            }
            else
            {
                lcd.printf("Alerta em: %02ds      ", segundosRestantes);
            }
        }
        else
        {
            lcd.print("Tampa: Fechada      ");
            lcd.setCursor(0, 2);
            lcd.print("Protecao: OK        ");
        }
    }
}