#include "dht22.h"
#include <DHT.h>
#include "lcd.h"
#include "tampa.h"

DHT dht(17, DHT22);

float tempAtual = 0.0f;
float umidAtual = 0.0f;
bool dhtFunciona = false;

const uint32_t INTERVALO_LEITURA_DHT_MS = 2000;
uint32_t ultimaLeituraDHT_ms = 0;

void iniciarSensorDHT()
{
    dht.begin();
    Serial.printf("Sensor DHT22 iniciado\n\r");
}

void lerSensorDHT()
{
    if (millis() - ultimaLeituraDHT_ms < INTERVALO_LEITURA_DHT_MS)
    {
        return;
    }
    ultimaLeituraDHT_ms = millis();

    float temp = dht.readTemperature();
    float umid = dht.readHumidity();

    if (isnan(temp) || isnan(umid))
    {
        dhtFunciona = false;
        Serial.printf("Erro: falha na leitura do Sensor DHT22\n\r");
        return;
    }

    tempAtual = temp;
    umidAtual = umid;
    dhtFunciona = true;
}

void telaDHT(bool forcarDesenho)
{
    static float ultimaTempDesenhada = -999.0f;
    static float ultimaUmidDesenhada = -999.0f;
    static bool ultimoStatusSensor = true;
    static bool ultimoEstadoTampa = false;

    bool tampaAtual = TampaEstaAberta();

    if (forcarDesenho ||
        dhtFunciona != ultimoStatusSensor ||
        tampaAtual != ultimoEstadoTampa ||
        abs(tempAtual - ultimaTempDesenhada) >= 0.1f ||
        abs(umidAtual - ultimaUmidDesenhada) >= 1.0f)
    {
        ultimoStatusSensor = dhtFunciona;
        ultimaTempDesenhada = tempAtual;
        ultimaUmidDesenhada = umidAtual;
        ultimoEstadoTampa = tampaAtual;

        if (dhtFunciona)
        {
            lcd.setCursor(0, 1);
            lcd.printf("Temp Interna: %.1fC  ", tempAtual);

            lcd.setCursor(0, 2);
            lcd.printf("Umid Interna: %.0f%%   ", umidAtual);
        }

        else
        {
            lcd.setCursor(0, 1);
            lcd.print("Erro no Sensor DHT  ");

            lcd.setCursor(0, 2);
            lcd.print("Verifique conexao   ");
        }
    }
}

float obterTemperaturaInterna()
{
    return tempAtual;
}

float obterUmidadeInterna()
{
    return umidAtual;
}

bool DhtEstaFuncionando()
{
    return dhtFunciona;
}