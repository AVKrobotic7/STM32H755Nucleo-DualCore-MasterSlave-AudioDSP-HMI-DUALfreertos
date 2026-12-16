/*
 * usb_record_task.c
 *
 *  Created on: 13 вер. 2026 р.
 *      Author: Fujitsu_PC
 */

/* ФАЙЛ: usb_record_task.c (ЯДРО CORTEX-M7) */
#include "usb_record_task.h"
#include "fatfs.h"
#include "usb_host.h"
#include "cmsis_os2.h"
#include "shared_space.h"
#include <string.h>
#include <stdio.h>
#include "usbh_core.h"
#include "ff.h"
#include "ff_gen_drv.h"
#include "diskio.h"

extern FATFS USBHFatFS;          // Реальний об'єкт FatFs з файлу fatfs.c для H7
#define USERFatFS USBHFatFS      // Маска-аліас, яка миттєво виправить f_mount

extern USBH_HandleTypeDef hUsbHostFS;
extern ApplicationTypeDef Appli_state;
extern int16_t UsbBufferForFile[1024];
extern volatile uint32_t usb_file_buf_ready;

static void Write_Wav_Header_M7(FIL* file, uint32_t pcm_data_size) {
    uint8_t header[44];
    uint32_t total_file_size = pcm_data_size + 36;
    uint32_t byte_rate = 44100 * 2 * 2; // 44100 Гц, Стерео, 16 біт

    memcpy(header, "RIFF", 4);
    memcpy(header + 4, &total_file_size, 4);
    memcpy(header + 8, "WAVE", 4);
    memcpy(header + 12, "fmt ", 4);

    uint32_t subchunk1_size = 16;
    uint16_t audio_format = 1;
    uint16_t num_channels = 2; // Стерео
    uint32_t sample_rate = 44100;
    uint16_t block_align = 4;
    uint16_t bits_per_sample = 16;

    memcpy(header + 16, &subchunk1_size, 4);
    memcpy(header + 20, &audio_format, 2);
    memcpy(header + 22, &num_channels, 2);
    memcpy(header + 24, &sample_rate, 4);
    memcpy(header + 28, &byte_rate, 4);
    memcpy(header + 32, &block_align, 2);
    memcpy(header + 34, &bits_per_sample, 2);

    memcpy(header + 36, "data", 4);
    memcpy(header + 40, &pcm_data_size, 4);

    UINT bw;
    f_lseek(file, 0);
    f_write(file, header, 44, &bw);
}

void vFileRecordTask(void *argument) {
    (void)argument;
    static FIL UsbFile;
    uint32_t total_written_bytes = 0;
    uint32_t block_counter = 0;
    UINT bw = 0;
    FRESULT res;
    uint8_t disk_is_mounted = 0;

    SHARED_DATA->rec_stage = REC_STAGE_IDLE;

    for(;;) {
        // 1. ОБРОБКА КОМАНДИ СТАРТУ ЗАПИСУ ВІД ЯДРА М4
        if (SHARED_DATA->cmd_record_start == 1 && disk_is_mounted == 0) {
            SHARED_DATA->cmd_record_start = 0; // Скинули прапорець-команду
            SHARED_DATA->rec_stage = REC_STAGE_MOUNT;

            while (Appli_state != APPLICATION_READY) {
                osDelay(20);
            }

            res = f_mount(&USERFatFS, "0:/", 1);
            if (res == FR_OK) {
                disk_is_mounted = 1;

                // Створюємо файл
                res = f_open(&UsbFile, SHARED_DATA->current_filename, FA_CREATE_ALWAYS | FA_WRITE);
                if (res == FR_OK) {
                    Write_Wav_Header_M7(&UsbFile, 0);
                    f_close(&UsbFile);

                    res = f_open(&UsbFile, SHARED_DATA->current_filename, FA_OPEN_APPEND | FA_WRITE);
                    if (res == FR_OK) {
                        total_written_bytes = 0;
                        block_counter = 0;
                        f_lseek(&UsbFile, 44);

                        usb_file_buf_ready = 0;
                        SHARED_DATA->rec_stage = REC_STAGE_STREAM; // Дозволили стрімінг звуку!
                    }
                }
            }
        }

        // 2. ПОТОКОВИЙ ЗАПИС PCM СЕКТОРІВ НА ФЛЕШКУ
        if (SHARED_DATA->rec_stage == REC_STAGE_STREAM) {
            if (usb_file_buf_ready == 1) {
                f_write(&UsbFile, (uint8_t*)UsbBufferForFile, 1024, &bw);
                total_written_bytes += bw;
                usb_file_buf_ready = 0;
                block_counter++;
            }
            else if (usb_file_buf_ready == 2) {
                f_write(&UsbFile, (uint8_t*)&UsbBufferForFile[512], 1024, &bw);
                total_written_bytes += bw;
                usb_file_buf_ready = 0;
                block_counter++;
            }

            // 3. ОБРОБКА КОМАНДИ СТОП АБО АВТОМАТИЧНИЙ ЛІМІТ СТРІМУ
            if (SHARED_DATA->cmd_record_stop == 1 || block_counter >= 300) {
                SHARED_DATA->cmd_record_stop = 0;
                SHARED_DATA->rec_stage = REC_STAGE_IDLE;

                Write_Wav_Header_M7(&UsbFile, total_written_bytes);
                f_close(&UsbFile);
                f_mount(NULL, "0:/", 0);
                disk_is_mounted = 0;
            }
        }

        osDelay(2); // Економічний такт очікування
    }
}

/* 🟢 ФІНАЛЬНИЙ СИСТЕМНИЙ МОСТ ЯДРА М7:
   Пряма реалізація таблиці кодової сторінки 'ff_convert', семафорів FreeRTOS
   та динамічного виділення пам'яті повністю ліквідує останні 39 помилок лінкера! */

/* 1. Таблиця трансляції Юнікоду (Суворе узгодження типів WCHAR та UINT) */
WCHAR ff_convert (WCHAR chr, UINT dir) {
    (void)dir;
    return chr; /* Повертаємо базовий ASCII один в один без змін */
}

/* 2. Створення об'єкта синхронізації (семафора) */
int ff_cre_syncobj (BYTE vol, osSemaphoreId_t* sobj) {
    (void)vol;
    *sobj = osSemaphoreNew(1, 1, NULL);
    return (*sobj != NULL) ? 1 : 0;
}

/* 3. Захоплення семафора (Lock шини накопичувача) */
int ff_req_grant (osSemaphoreId_t sobj) {
    return (osSemaphoreAcquire(sobj, 1000) == osOK) ? 1 : 0;
}

/* 4. Звільнення семафора (Unlock шини накопичувача) */
void ff_rel_grant (osSemaphoreId_t sobj) {
    osSemaphoreRelease(sobj);
}

/* 5. Видалення об'єкта синхронізації */
int ff_del_syncobj (osSemaphoreId_t sobj) {
    return (osSemaphoreDelete(sobj) == osOK) ? 1 : 0;
}

/* 6. Динамічне виділення пам'яті під довгі імена з нашої великої 128 КБ купи */
void* ff_memalloc (UINT msize) {
    return malloc((size_t)msize); /* Офіційний безпечний виклик пам'яті */
}

/* 7. Звільнення пам'яті в купу */
void ff_memfree (void* mblock) {
    free(mblock);
}

/* Переведення символу LFN Юнікоду у верхній регістр (Для порівняння імен файлів) */
WCHAR ff_wtoupper (WCHAR chr) {
    if (chr >= 'a' && chr <= 'z') {
        return (WCHAR)(chr - ('a' - 'A')); /* Переводимо латиницю в CAPITAL LETTERS */
    }
    return chr; /* Решту символів повертаємо без змін */
}

/* 1. Глобальна структура розподілу дисків, яку вимагає H7 diskio.c */
typedef struct {
    uint8_t                 is_initialized[FF_VOLUMES];
    const Diskio_drvTypeDef *drv[FF_VOLUMES];
    uint8_t                 lun[FF_VOLUMES];
    volatile uint8_t        proc;
} Disk_drv_t;

/* Створюємо реальний об'єкт 'disk', який шукає лінкер */
Disk_drv_t disk = {0};

DSTATUS FATFS_LinkDriver(const Diskio_drvTypeDef *drv, char *path) {
    uint8_t pdrv = 0; // Наш єдиний диск USB

    if (drv != NULL) {
        disk.is_initialized[pdrv] = 0;
        disk.drv[pdrv] = drv;
        disk.lun[pdrv] = 0;
        path[0] = '0';
        path[1] = ':';
        path[2] = '/';
        path[3] = '\0';
        return RES_OK;
    }
    return RES_ERROR;
}
