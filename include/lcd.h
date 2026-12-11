#ifndef TELA_LCD_H
#define TELA_LCD_H

#include <Arduino.h>
#include <LiquidCrystal_I2C.h> 

// Avisa aos outros arquivos que o 'lcd' existe
extern LiquidCrystal_I2C lcd;

void iniciarLcd();
void telaStatusConexao(bool forcarDesenho);

#endif