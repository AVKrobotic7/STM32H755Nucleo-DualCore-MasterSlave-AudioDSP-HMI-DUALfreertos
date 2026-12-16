#ifndef __TASK_DISPLAY_H
#define __TASK_DISPLAY_H

#include "cmsis_os2.h"

// Глобальний дескриптор FreeRTOS для таска дисплея ядра Cortex-M4
extern osThreadId_t vDisplayTaskHandle;

/**
  * @brief  Потік управління, зміни екранів та плавного біжучого рядка (Ядро M4)
  */
void StartDisplayTask(void *argument);

#endif /* __TASK_DISPLAY_H */

