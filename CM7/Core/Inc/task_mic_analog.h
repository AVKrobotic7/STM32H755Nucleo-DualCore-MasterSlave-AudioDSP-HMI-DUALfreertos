#ifndef TASK_MIC_ANALOG_H
#define TASK_MIC_ANALOG_H

#include "cmsis_os2.h"

// Експорт глобального дескриптора FreeRTOS для таска звуку ядра Cortex-M7
extern osThreadId_t vMicTaskHandle;

// Прототипи функцій управління та старту аудіо-потоку 6 мікрофонів
void Init_MicAnalog_Task(void);
void Start_MicAnalog_Task(void *argument);

#endif /* TASK_MIC_ANALOG_H */
