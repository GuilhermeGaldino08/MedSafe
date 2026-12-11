#include "lcd.h"
#include "conectividade_aws.h"
#include "api_clima.h"
#include "api_horario.h"

LiquidCrystal_I2C lcd(0x27, 20, 4);

void iniciarLcd() {
    lcd.init();      
    lcd.backlight();
    lcd.clear();
}

void telaStatusConexao(bool forcarDesenho)
{
    static bool ultimoWifi = false;
    static bool ultimoMqtt = false;
    static bool ultimaApiClima = false;
    static bool ultimaApiHora = false;

    bool wifiAtual = wifiConectado();
    bool mqttAtual = mqttConectado();
    bool climaAtual = ApiClimaEstaFuncionando();
    bool horaAtual = ApiHorarioEstaFuncionando();

    if (forcarDesenho ||
        wifiAtual != ultimoWifi ||
        mqttAtual != ultimoMqtt ||
        climaAtual != ultimaApiClima ||
        horaAtual != ultimaApiHora)
    {
        ultimoWifi = wifiAtual;
        ultimoMqtt = mqttAtual;
        ultimaApiClima = climaAtual;
        ultimaApiHora = horaAtual;

        //* Linha 0: Título da tela técnica
        lcd.setCursor(0, 0);
        lcd.print("== STATUS REDE ==");

        //* Linha 1: Wi-Fi
        lcd.setCursor(0, 1);
        lcd.printf("Wi-Fi: %s ", wifiAtual ? "Conectado " : "Sem Internet");

        //* Linha 2: AWS IoT Core (MQTT)
        lcd.setCursor(0, 2);
        lcd.printf("AWS IoT: %s ", mqttAtual ? "Online " : "Offline ");

        //* Linha 3: APIs Externas
        lcd.setCursor(0, 3);
        if (!wifiAtual)
        {
            lcd.print("APIs: Aguard. WiFi ");
        }
        else if (climaAtual && horaAtual)
        {
            lcd.print("APIs: OK ");
        }
        else
        {
            lcd.print("APIs: Falha/Offline ");
        }
    }
}