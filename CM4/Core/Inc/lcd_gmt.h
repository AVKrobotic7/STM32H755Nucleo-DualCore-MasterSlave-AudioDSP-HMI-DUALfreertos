/*
 * lcd_gmt.h
 *
 *  Created on: 19 лип. 2026 р.
 *      Author: AVKrobotics
 */

#ifndef __LCD_GMT_H__
#define __LCD_GMT_H__

#include "fonts.h"
#include "main.h" // ТУТ лежить автоматичний інклуд stm32h7xx_hal.h та структура SHARED_MSG_ADDR

// ПРЯМИЙ ВЕКТОРНИЙ BIT-BANG ПОРТІВ ПЛАТИ H755 ЧЕРЕЗ BSRR (Ядро M4)
#define SCL_L()    (GPIOA->BSRR = (uint32_t)GPIO_PIN_5 << 16U)  // PA5 = 0
#define SCL_H()    (GPIOA->BSRR = GPIO_PIN_5)                   // PA5 = 1

#define SDA_L()    (GPIOD->BSRR = (uint32_t)GPIO_PIN_7 << 16U)  // PD7 = 0
#define SDA_H()    (GPIOD->BSRR = GPIO_PIN_7)                   // PD7 = 1

#define CS_L()     (GPIOD->BSRR = (uint32_t)GPIO_PIN_13 << 16U) // PD13 = 0
#define CS_H()     (GPIOD->BSRR = GPIO_PIN_13)                  // PD13 = 1

#define DC_L()     (GPIOD->BSRR = (uint32_t)GPIO_PIN_14 << 16U) // PD14 = 0 (Команда)
#define DC_H()     (GPIOD->BSRR = GPIO_PIN_14)                  // PD14 = 1 (Дані)

#define RESET_L()  (GPIOD->BSRR = (uint32_t)GPIO_PIN_15 << 16U) // PD15 = 0
#define RESET_H()  (GPIOD->BSRR = GPIO_PIN_15)                  // PD15 = 1

// Палітра кольорів RGB565
#define BLACK   0x0000
#define WHITE   0xFFFF
#define RED     0xF800
#define GREEN   0x07E0
#define BLUE    0x001F
#define YELLOW  0xFFE0
#define CYAN    0x07FF
#define MAGENTA 0xF811

// Прототипи функцій низькорівневого Bit-Bang драйвера дисплея
void ST7789_Init(void);
void ST7789_Fill_Color(uint16_t color);
void ST7789_DrawPixel(uint16_t x, uint16_t y, uint16_t color);
void ST7789_DrawFilledRectangle(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);

// Геометричні примітиви Брезенхема (Узгоджено з st7789.c)
void ST7789_DrawLine(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color);
void ST7789_DrawRectangle(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);

// Функції виводу каліброваних шрифтів Waveshare та біжучого рядка
void ST7789_WriteChar(uint16_t x, uint16_t y, char ch, FontDef font, uint16_t color, uint16_t bgcolor);
void ST7789_WriteString(uint16_t x, uint16_t y, const char *str, FontDef font, uint16_t color, uint16_t bgcolor);
void ST7789_UpdateTicker(void);

#endif // __LCD_GMT_H__
