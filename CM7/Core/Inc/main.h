/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32h7xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

#include <stdint.h>

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/

/* USER CODE BEGIN Private defines */

#define __ST7789_H__



#define ST7789_WIDTH   320
#define ST7789_HEIGHT  240

// Фіксовані розміри реалтайм буферів звуку
#define ADC_BUF_SIZE    512
#define AUDIO_BUF_SIZE  1024

// Структура між'ядерного мікросхеми зв'язку в SRAM4 (Non-cacheable зона D3)
typedef struct {
    uint32_t peak_volume;   // Розрахований ядром М7 рівень гучності (0..32768)
    uint32_t system_ticks;  // Загальний лічильник кадру для заставки
} InterCoreMsg_t;

// Покажчик на жорстку апаратну адресу спільної оперативної пам'яті SRAM4
#define SHARED_MSG_ADDR   ((InterCoreMsg_t *)0x38000000)

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
