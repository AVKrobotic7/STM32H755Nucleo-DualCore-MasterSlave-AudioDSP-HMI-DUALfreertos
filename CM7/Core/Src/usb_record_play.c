/*
 * usb_record_play.c
 *
 *  Created on: 13 вер. 2026 р.
 *      Author: Fujitsu_PC
 */

/* ФАЙЛ: usb_record_play.c (ЯДРО CORTEX-M7) */
#include "usb_record_play.h"
#include "fatfs.h"
#include "usb_host.h"
#include "cmsis_os2.h"
#include "shared_space.h"
#include "sai.h"
#include <string.h>
#include "usbh_core.h"

extern FATFS USBHFatFS;          // Реальний об'єкт FatFs з файлу fatfs.c для H7
#define USERFatFS USBHFatFS      // Маска-аліас, яка миттєво виправить f_mount


#define PLAY_BUFF_SIZE    2048
extern uint16_t PcmTxBuffer[1024 * 2]; // Зовнішній буфер передачі на ЦАП з task_mic_analog.c
extern volatile uint8_t playState;
extern ApplicationTypeDef Appli_state;
osThreadId_t AudioPlayTaskHandle = NULL;

void vAudioPlayTask(void *argument) {
    (void)argument;
    static FIL PlayFile;
    FRESULT res;
    UINT br = 0;
    uint8_t wav_header[44];

    for(;;) {
        osDelay(50);

        // ОБРОБКА КОМАНДИ СТАРТУ ПЛЕЄРА ВІД ЯДРА М4
        if (SHARED_DATA->cmd_playback_start == 1) {
            SHARED_DATA->cmd_playback_start = 0;

            while (Appli_state != APPLICATION_READY) {
                osDelay(20);
            }

            res = f_mount(&USERFatFS, "0:/", 1);
            if (res == FR_OK) {
                res = f_open(&PlayFile, SHARED_DATA->current_filename, FA_READ);
                if (res == FR_OK) {
                    f_read(&PlayFile, wav_header, 44, &br);

                    // Початкове наповнення буфера відтворення
                    f_read(&PlayFile, (uint8_t*)PcmTxBuffer, PLAY_BUFF_SIZE * 2, &br);

                    extern SAI_HandleTypeDef hsai_BlockB2;
                    playState = 2; // IDLE
                    HAL_SAI_Transmit_DMA(&hsai_BlockB2, (uint8_t*)PcmTxBuffer, PLAY_BUFF_SIZE * 2);

                    while (br > 0 && SHARED_DATA->cmd_playback_stop == 0) {
                        if (playState == 0) { // HALF коллбек від переривання SAI
                            f_read(&PlayFile, (uint8_t*)PcmTxBuffer, PLAY_BUFF_SIZE, &br);
                            playState = 2;
                        }
                        else if (playState == 1) { // FULL коллбек від переривання SAI
                            f_read(&PlayFile, (uint8_t*)&PcmTxBuffer[PLAY_BUFF_SIZE], PLAY_BUFF_SIZE, &br);
                            playState = 2;
                        }
                        osDelay(1);
                    }

                    HAL_SAI_DMAStop(&hsai_BlockB2);
                    f_close(&PlayFile);
                }
                f_mount(NULL, "0:/", 0);
            }
            SHARED_DATA->cmd_playback_stop = 0;
            SHARED_DATA->current_screen = SCREEN_MENU; // Автоповернення в меню після фінішу
        }
    }
}

void AudioPlayTask_Register(void) {
    const osThreadAttr_t playTask_attributes = {
        .name = "AudioPlayTask",
        .stack_size = 1024 * 4,
        .priority = (osPriority_t) osPriorityNormal,
    };
    AudioPlayTaskHandle = osThreadNew(vAudioPlayTask, NULL, &playTask_attributes);
}

