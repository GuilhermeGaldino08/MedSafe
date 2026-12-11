#ifndef ALARME_H
#define ALARME_H

#include <Arduino.h>

void iniciarAlarme();
void atualizarAlarme();

void alternarIntervaloPadraoAlarme();  
void definirIntervaloAlarmeRemoto(int horas); 
void definirIntervaloAlarmeSegundos(int segundos);
void confirmarDoseTomada();      

bool AlarmeDoseEstaAtivo();
void telaAlarme(bool forcarDesenho);

#endif