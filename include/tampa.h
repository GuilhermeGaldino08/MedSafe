#ifndef TAMPA_H
#define TAMPA_H

#include <Arduino.h>

void iniciarSensorTampa();
void atualizarSensorTampa();

bool TampaEstaAberta();
bool AlertaTampaEstaAberta();

void telaTampa(bool forcarDesenho);

#endif