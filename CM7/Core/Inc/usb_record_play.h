/*
 * usb_record_play.h
 *
 *  Created on: 13 вер. 2026 р.
 *      Author: Fujitsu_PC
 */

#ifndef INC_USB_RECORD_PLAY_H_
#define INC_USB_RECORD_PLAY_H_

#include "main.h"

/**
  * @brief  Реєстрація та запуск нового потоку відтворення в операційній системі FreeRTOS
  */
void AudioPlayTask_Register(void);

/**
  * @brief  Робоча функція-тіло потоку відтворення для планувальника
  */
void vAudioPlayTask(void *argument);

#endif /* INC_USB_RECORD_PLAY_H_ */
