/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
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

/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os2.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "shared_space.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */
/* USER CODE END Variables */

/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 512 * 4, // 2 КБ стеку под нужды фонового USB стека
  .priority = (osPriority_t) osPriorityHigh,
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */
/* 🟢 ЕКСПОРТ ПРОТОТИПІВ АУДІО ТА ДИСКОВИХ ПОТОКІВ ЯДРА М7 */
void Start_MicAnalog_Task(void *argument);
void vFileRecordTask(void *argument);
void AudioPlayTask_Register(void);
/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void *argument);

extern void MX_USB_HOST_Init(void);
void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */
  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */

  /* 🟢 ЗАПУСКАЄМО П ПОРТОВАНІ ТАСКИ ОБРОБКИ ЗВУКУ, FATFS ТА ПЛЕЄРА НА ЯДРІ М7 */

  // 1. Потік обробки 6 мікрофонів (Ультра-пріоритет реального часу)
  const osThreadAttr_t micTask_attributes = {
    .name = "MicTask",
    .stack_size = 512 * 4,
    .priority = (osPriority_t) osPriorityRealtime,
  };
  osThreadNew(Start_MicAnalog_Task, NULL, &micTask_attributes);

  // 2. Потік потокового дискового запису FATFS блоками по 4096 байт
  const osThreadAttr_t fileTask_attributes = {
    .name = "FileTask",
    .stack_size = 2048 * 4, // Розширено до 8 КБ під сектори USB флешки
    .priority = (osPriority_t) osPriorityNormal,
  };
  osThreadNew(vFileRecordTask, NULL, &fileTask_attributes);

  // 3. Реєстрація та запуск ОСРВ-плеєра відтворення звукових файлів з USB
  AudioPlayTask_Register();

  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */
}

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread (USB Core Manager).
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* init code for USB_HOST */
  MX_USB_HOST_Init();
  /* USER CODE BEGIN StartDefaultTask */
  extern void MX_USB_HOST_Process(void);

  /* Infinite loop */
  for(;;)
  {
    // Безперервне фонове обслуговування шинних пакетів USB Mass Storage накопичувача
    MX_USB_HOST_Process();
    osDelay(1);
  }
  /* USER CODE END StartDefaultTask */
}

/* USER CODE BEGIN Application */
/* USER CODE END Application */
