#ifndef API_CLIMA_H
#define API_CLIMA_H

#include <Arduino.h>

void inciarApiClima();
void atualizarApiClima();

float obterTemperaturaExterna();
float obterUmidadeExterna();

bool ApiClimaEstaFuncionando();

void telaClima(bool forcarDesenho);

#endif