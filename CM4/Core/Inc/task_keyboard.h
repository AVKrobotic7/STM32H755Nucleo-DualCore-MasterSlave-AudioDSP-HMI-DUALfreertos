/*
 * task_keyboard.h
 *
 *  Created on: 6 вер. 2026 р.
 *      Author: Fujitsu_PC
 */

#ifndef TASK_KEYBOARD_H_
#define TASK_KEYBOARD_H_

#include "main.h"

/* Прив'язка апаратних дефайнів ліній PG10 - PG13 під кнопки Key1 - Key4 */
#define key1_Pin           GPIO_PIN_10
#define key1_GPIO_Port     GPIOG
#define key2_Pin           GPIO_PIN_11
#define key2_GPIO_Port     GPIOG
#define key3_Pin           GPIO_PIN_12
#define key3_GPIO_Port     GPIOG
#define key4_Pin           GPIO_PIN_13
#define key4_GPIO_Port     GPIOG

/* Прототип головного потоку FreeRTOS */
void StartKeyboardTask(void *argument);

#endif /* TASK_KEYBOARD_H_ */
