#ifndef DHT222_H
#define DHT22_H

#include <Arduino.h>

void iniciarSensorDHT();
void lerSensorDHT();
void telaDHT(bool forcarDesenho);

float obterTemperaturaInterna();
float obterUmidadeInterna();
bool DhtEstaFuncionando();

#endif