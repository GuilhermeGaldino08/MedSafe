#include "alarme.h"
#include "lcd.h"

const uint8_t INTERVALOS_PADRAO[] = {6, 8, 12, 24};
uint8_t indiceIntervalo = 1; //* Começa em 8h por padrão

uint8_t intervaloAtualHoras = 8;
bool modoRemotoAtivo = false; //* Indica se o horário veio da AWS

uint32_t inicioContagemDose_ms = 0;
uint32_t duracaoDose_ms = 8UL * 3600UL * 1000UL; //* 8 horas em milissegundos
bool alarmeDoseDisparado = false;

//* Vem por padrão em 8h (horario mais comum)
void iniciarAlarme()
{
    intervaloAtualHoras = INTERVALOS_PADRAO[indiceIntervalo];
    duracaoDose_ms = (uint32_t)intervaloAtualHoras * 3600000UL; //* Multiplica o valor por 1 hora em ms
    inicioContagemDose_ms = millis();
    alarmeDoseDisparado = false;

    Serial.printf("Alarme de medicacao iniciado: a cada %dh\n\r", intervaloAtualHoras);
}

void alternarIntervaloPadraoAlarme()
{
    indiceIntervalo = (indiceIntervalo + 1) % 4; //* Gerencia os intervalos ao segurar o botão de troca
    intervaloAtualHoras = INTERVALOS_PADRAO[indiceIntervalo];
    modoRemotoAtivo = false;

    duracaoDose_ms = (uint32_t)intervaloAtualHoras * 3600000UL;
    inicioContagemDose_ms = millis(); //* Reinicia a contagem com o novo intervalo
    alarmeDoseDisparado = false;

    Serial.printf("Novo intervalo local definido: %dh\n\r", intervaloAtualHoras);
}

void definirIntervaloAlarmeRemoto(int horas)
{
    //* Guarda: Se os valores foram não habituais o sistema não aceita
    if (horas <= 0 || horas > 48)
        return;

    intervaloAtualHoras = (uint8_t)horas;
    modoRemotoAtivo = true;

    duracaoDose_ms = (uint32_t)intervaloAtualHoras * 3600000UL; //* Multiplica o valor escolhido pelo usuário por 1h em ms
    inicioContagemDose_ms = millis();
    alarmeDoseDisparado = false;

    Serial.printf("Intervalo REMOTO (AWS) definido: %dh\n\r", intervaloAtualHoras);
}

//* FUNÇÃO APENAS PARA TESTE VIA AWS NA APRESENTAÇÃO    
void definirIntervaloAlarmeSegundos(int segundos)
{
    if (segundos <= 0)
        return;

    intervaloAtualHoras = 0; //* Mostra 00h (AWS) no LCD
    modoRemotoAtivo = true;

    duracaoDose_ms = (uint32_t)segundos * 1000UL; //* Multiplica o valor escolhido por 1s em ms
    inicioContagemDose_ms = millis();
    alarmeDoseDisparado = false;

    Serial.printf("Teste REMOTO (AWS) definido: %ds\n\r", segundos);
}

//* Encerra o alarme quando o usuário apertar o botão de confirmar dose tomada
void confirmarDoseTomada()
{
    if (alarmeDoseDisparado)
    {
        alarmeDoseDisparado = false;
        inicioContagemDose_ms = millis(); //* Reinicia o ciclo para a próxima dose automaticamente
        Serial.printf("Dose confirmada! Proximo alarme em %dh\n\r", intervaloAtualHoras);
    }
}

//* Verifica se já deu o horario de tomar o remedio e dispara o alarme
void atualizarAlarme()
{
    if (!alarmeDoseDisparado)
    {
        if (millis() - inicioContagemDose_ms >= duracaoDose_ms)
        {
            alarmeDoseDisparado = true;
            Serial.printf("ALARME: HORA DE TOMAR O REMEDIO!\n\r");
        }
    }
}

bool AlarmeDoseEstaAtivo()
{
    return alarmeDoseDisparado;
}

//* Função que gerencia a tela de alarme
void telaAlarme(bool forcarDesenho)
{
    static uint32_t ultimoSegundoRestante = 999999;
    static uint8_t ultimoIntervaloDesenhado = 0;
    static bool ultimoEstadoDisparado = false;

    uint32_t segundosRestantes = 0;
    if (!alarmeDoseDisparado)
    {
        uint32_t decorrido = millis() - inicioContagemDose_ms;
        if (decorrido < duracaoDose_ms)
        {
            segundosRestantes = (duracaoDose_ms - decorrido) / 1000;
        }
    }

    if (forcarDesenho ||
        intervaloAtualHoras != ultimoIntervaloDesenhado ||
        alarmeDoseDisparado != ultimoEstadoDisparado ||
        (!alarmeDoseDisparado && segundosRestantes != ultimoSegundoRestante))
    {
        ultimoIntervaloDesenhado = intervaloAtualHoras;
        ultimoEstadoDisparado = alarmeDoseDisparado;
        ultimoSegundoRestante = segundosRestantes;

        //* Mostra o intervalo atual e se foi configurado localmente ou pela AWS
        lcd.setCursor(0, 1);
        lcd.printf("Dose: %02dh (%s)   ", intervaloAtualHoras, modoRemotoAtivo ? "AWS" : "Local");

        lcd.setCursor(0, 2);
        if (alarmeDoseDisparado)
        {
            lcd.print("HORA DO REMEDIO!    ");
        }
        else
        {
            uint16_t h = segundosRestantes / 3600;
            uint8_t m = (segundosRestantes % 3600) / 60;
            uint8_t s = segundosRestantes % 60;
            lcd.printf("Prox em: %02d:%02d:%02d   ", h, m, s);
        }
    }
}