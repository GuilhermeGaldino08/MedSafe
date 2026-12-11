#ifndef ALERTAS_H
#define ALERTAS_H

#include <Arduino.h>

void iniciarAlertas();
void atualizarAlertas();
void silenciarAlarmeSonoro(); 

bool AlertaEstaAtivo();
String obterStatusAlerta(); 

#endif