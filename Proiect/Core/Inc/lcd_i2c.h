/*
 * lcd_i2c.h
 *
 *  Created on: Dec 12, 2026
 *      Author: User
 */

#ifndef LCD_I2C_H
#define LCD_I2C_H

#include "stm32f4xx_hal.h"

void LCD_Init(I2C_HandleTypeDef *hi2c);
void LCD_Clear(void);
void LCD_SetCursor(uint8_t rand, uint8_t coloana);
void LCD_Print(const char *text);

#endif
