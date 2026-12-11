#ifndef API_HORARIO_H
#define API_HORARIO_H

#include <Arduino.h>

void iniciarApiHorario();
void atualizarApiHorario();
void atualizarSegundos();

bool ApiHorarioEstaFuncionando();

void telaHorario(bool forcarDesenho);

#endif