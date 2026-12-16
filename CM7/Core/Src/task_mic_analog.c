//AVKrobotics 08072026

/* ФАЙЛ: task_mic_analog.c (ЯДРО CORTEX-M7) */
#include <stdlib.h>
#include <string.h>
#include "main.h"
#include "cmsis_os2.h"
#include "FreeRTOS.h"
#include "task.h"
#include "shared_space.h"
#include "sai.h"
#include "adc.h"

#define ADC_BUF_SIZE       512
#define AUDIO_BUF_SIZE     1024

// Глобальні апаратні буфери в області AxiSRAM (Домен D1)
ALIGN_32BYTES(uint16_t Adc1RxBuffer[ADC_BUF_SIZE * 2]);
ALIGN_32BYTES(uint16_t Adc2RxBuffer[ADC_BUF_SIZE * 2]);
ALIGN_32BYTES(uint16_t PdmRxBuffer[AUDIO_BUF_SIZE * 2]);
ALIGN_32BYTES(uint16_t PcmTxBuffer[AUDIO_BUF_SIZE * 2]);

// Буфер накопичення моно-сигналу для FileTask запису
int16_t UsbBufferForFile[AUDIO_BUF_SIZE];
volatile uint32_t usb_file_buf_ready = 0;

osThreadId_t vMicTaskHandle = NULL;
static volatile uint8_t dma_bank_ready = 0;
static uint32_t intro_counter = 0;

static float hpf_w = 0.0f;
static float lpf_w1 = 0.0f, lpf_w2 = 0.0f;

// Показники стану відтворення для плеєра
volatile uint8_t playState = 2; // 0-HALF, 1-FULL, 2-IDLE

static void Generate_Fast_Tone(uint16_t *buffer, uint32_t length, uint32_t tick) {
    uint32_t period = 32 + ((tick / 50) % 4) * 8;
    for (uint32_t i = 0; i < length; i++) {
        buffer[i] = ((i + (tick * length)) % period < period / 2) ? 0x2000 : 0xE000;
    }
}

static inline int16_t Pdm_To_Pcm_Decimate(uint8_t *pdm_ptr) {
    uint32_t ones = 0;
    for(uint8_t i = 0; i < 8; i++) {
        ones += __builtin_popcount(pdm_ptr[i]); // Апаратний Хеммінг за 1 такт!
    }
    return (int16_t)((ones * 1024) - 32768);
}

void Start_MicAnalog_Task(void *argument) {
    extern ADC_HandleTypeDef hadc1;
    extern ADC_HandleTypeDef hadc2;
    extern SAI_HandleTypeDef hsai_BlockB2;
    extern SAI_HandleTypeDef hsai_BlockA3;
    extern TIM_HandleTypeDef htim2;

    vMicTaskHandle = xTaskGetCurrentTaskHandle();
    intro_counter = 0;

    HAL_TIM_Base_Start(&htim2);
    HAL_ADC_Start_DMA(&hadc1, (uint32_t*)Adc1RxBuffer, ADC_BUF_SIZE * 2);
    HAL_ADC_Start_DMA(&hadc2, (uint32_t*)Adc2RxBuffer, ADC_BUF_SIZE * 2);
    HAL_SAI_Receive_DMA(&hsai_BlockA3, (uint8_t*)PdmRxBuffer, AUDIO_BUF_SIZE * 2);
    HAL_SAI_Transmit_DMA(&hsai_BlockB2, (uint8_t*)PcmTxBuffer, AUDIO_BUF_SIZE * 2);

    for(;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        uint8_t bank = dma_bank_ready;

        uint16_t *a1_src   = &Adc1RxBuffer[bank * ADC_BUF_SIZE];
        uint16_t *a2_src   = &Adc2RxBuffer[bank * ADC_BUF_SIZE];
        uint8_t  *pdm_src  = (uint8_t *)&PdmRxBuffer[bank * AUDIO_BUF_SIZE];
        uint16_t *pcm_dst  = &PcmTxBuffer[bank * AUDIO_BUF_SIZE];

        // 1. РЕЖИМ ЗАСТАВКИ
        if (intro_counter < 564) {
            Generate_Fast_Tone(pcm_dst, AUDIO_BUF_SIZE, intro_counter);
            intro_counter++;
        }
        // 2. АКТИВНИЙ РЕЖИМ ВІДТВОРЕННЯ З USB (Мікрофони сплять)
        else if (SHARED_DATA->current_screen == SCREEN_PLAYBACK) {
            // Аудіотракт повністю віддається плеєру, обробка йде в usb_record_play.c
            continue;
        }
        // 3. ШТАТНИЙ РЕЖИМ: МІКРОФОНИ -> ЦАП / VU-МЕТР / ФАЙЛ
        else {
            uint32_t peak_val = 0;

            for (uint32_t i = 0; i < AUDIO_BUF_SIZE; i += 2) {
                int16_t mic1 = (int16_t)(a1_src[i] & 0x0FFF) - 2048;
                int16_t mic2 = (int16_t)(a1_src[i+1] & 0x0FFF) - 2048;
                int16_t mic3 = (int16_t)(a2_src[i] & 0x0FFF) - 2048;
                int16_t mic4 = (int16_t)(a2_src[i+1] & 0x0FFF) - 2048;

                int16_t mems_left  = Pdm_To_Pcm_Decimate(&pdm_src[i * 8]);
                int16_t mems_right = Pdm_To_Pcm_Decimate(&pdm_src[(i + 1) * 8]);

                int32_t mixed = ((int32_t)mic1 + mic2 + mic3 + mic4) << 3;
                mixed += (int32_t)mems_left + mems_right;
                mixed /= 6;

                // Фільтрація HPF + LPF
                float sample_f = (float)mixed;
                hpf_w = hpf_w + 0.05f * (sample_f - hpf_w);
                sample_f -= hpf_w;
                lpf_w1 = lpf_w1 + 0.4f * (sample_f - lpf_w1);
                lpf_w2 = lpf_w2 + 0.4f * (lpf_w1 - lpf_w2);
                sample_f = lpf_w2;

                int32_t amplified = ((int32_t)sample_f) << 1;
                if (amplified > 32767)  amplified = 32767;
                if (amplified < -32768) amplified = -32768;

                // Виводимо звук у кодек ЦАП (якщо не режим СТОП)
                if (SHARED_DATA->current_screen != SCREEN_STOP) {
                    pcm_dst[i]   = (uint16_t)amplified;
                    pcm_dst[i+1] = (uint16_t)amplified;
                } else {
                    pcm_dst[i]   = 0;
                    pcm_dst[i+1] = 0;
                }

                // Наповнюємо буфер для дискової таски, якщо йде запис
                if (SHARED_DATA->rec_stage == REC_STAGE_STREAM) {
                    UsbBufferForFile[i]   = (int16_t)amplified;
                    UsbBufferForFile[i+1] = (int16_t)amplified;
                }

                uint32_t abs_val = abs(amplified);
                if (abs_val > peak_val) peak_val = abs_val;
            }

            // Масштабуємо та віддаємо рівні в SRAM4 для екрана М4
            uint8_t vol_byte = (uint8_t)((peak_val * 100) / 32768);
            if (vol_byte > 100) vol_byte = 100;

            SHARED_DATA->vu_adc_1 = vol_byte;
            SHARED_DATA->vu_adc_2 = vol_byte;
            SHARED_DATA->vu_mems_l = vol_byte;
            SHARED_DATA->vu_mems_r = vol_byte;

            // Сигнал дисковій тасці про готовність банку пам'яті
            if (SHARED_DATA->rec_stage == REC_STAGE_STREAM) {
                usb_file_buf_ready = (bank == 0) ? 1 : 2;
            }
        }
    }
}

/* КОЛЛБЕКИ DMA ДЛЯ ЯДРА М7 */
void HAL_SAI_RxHalfCpltCallback(SAI_HandleTypeDef *hsai) {
    if (hsai->Instance == SAI3_Block_A) {
        dma_bank_ready = 0;
        if (vMicTaskHandle != NULL) { vTaskNotifyGiveFromISR(vMicTaskHandle, NULL); }
    }
}

void HAL_SAI_RxCpltCallback(SAI_HandleTypeDef *hsai) {
    if (hsai->Instance == SAI3_Block_A) {
        dma_bank_ready = 1;
        if (vMicTaskHandle != NULL) { vTaskNotifyGiveFromISR(vMicTaskHandle, NULL); }
    }
}

void HAL_SAI_TxHalfCpltCallback(SAI_HandleTypeDef *hsai) {
    if (hsai->Instance == SAI2_Block_B && SHARED_DATA->current_screen == SCREEN_PLAYBACK) {
        playState = 0; // HALF
        extern osThreadId_t AudioPlayTaskHandle;
        if (AudioPlayTaskHandle != NULL) { vTaskNotifyGiveFromISR((TaskHandle_t)AudioPlayTaskHandle, NULL); }
    }
}

void HAL_SAI_TxCpltCallback(SAI_HandleTypeDef *hsai) {
    if (hsai->Instance == SAI2_Block_B && SHARED_DATA->current_screen == SCREEN_PLAYBACK) {
        playState = 1; // FULL
        extern osThreadId_t AudioPlayTaskHandle;
        if (AudioPlayTaskHandle != NULL) { vTaskNotifyGiveFromISR((TaskHandle_t)AudioPlayTaskHandle, NULL); }
    }
}
