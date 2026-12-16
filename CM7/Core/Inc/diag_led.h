#ifndef __DIAG_LED_H
#define __DIAG_LED_H

#include "stm32h7xx_hal.h"

/* Маски для управления пинами Порта E */
#define DIAG_PE0_PIN         GPIO_PIN_0
#define DIAG_PE2_8_PINS      (GPIO_PIN_2 | GPIO_PIN_3 | GPIO_PIN_4 | \
                              GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7 | GPIO_PIN_8)

/**
  * @brief  Инициализация выводов GPIO Порта E для диагностической платы BTE18-10.
  *         (Пины дисплея вынесены в проект ядра М4 для защиты от HardFault).
  */
void DIAG_LED_Init(void);

/**
  * @brief  Включение выбранного шага диагностики (0..7)
  *         Шаги 0..6 транслируются на выводы PE2..PE8, шаг 7 — на вывод PE0.
  */
#define DIAG_LED_ON(step)   do { \
                                if ((step) == 7) { GPIOE->BSRR = (1U << 0U); } \
                                else { GPIOE->BSRR = (1U << ((step) + 2U)); } \
                            } while(0)

/**
  * @brief  Выключение выбранного шага диагностики (0..7)
  */
#define DIAG_LED_OFF(step)  do { \
                                if ((step) == 7) { GPIOE->BSRR = (1U << 16U); } \
                                else { GPIOE->BSRR = (1U << ((step) + 2U + 16U)); } \
                            } while(0)

/**
  * @brief  Инверсия состояния (мигание) выбранного шага отладки (0..7)
  */
#define DIAG_LED_TOGGLE(step) do { \
                                if ((step) == 7) { GPIOE->ODR ^= (1U << 0U); } \
                                else { GPIOE->ODR ^= (1U << ((step) + 2U)); } \
                              } while(0)

#endif /* __DIAG_LED_H */
