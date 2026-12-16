// AVKrobotics - Потік відображення інтерфейсу ядра M4 з ПІД-графікою (Projekt25)
/*
 * ====================================================================
 * AVKrobotics - Модуль HMI відображення інтерфейсу ядра M4 (Projekt25)
 * Частина 1: Підключення модулів, конфігурація та базовий тайтл-бар
 * ====================================================================
 */
/*
 * ====================================================================
 * AVKrobotics - Модуль HMI відображення інтерфейсу ядра M4 (Projekt25)
 * ====================================================================
 */
#include "main.h"
#include "cmsis_os2.h"
#include "fonts.h"        // Шрифти Waveshare
#include "shared_space.h" // Наш спільний міст пам'яті в SRAM4 (0x38000000)
#include "lcd_gmt.h"       // ФІКС 1: ПІДКЛЮЧАЄМО КОЛЬОРИ ТА ПРОТОТИПИ З ДРАЙВЕРА
#include <stdio.h>
#include <stdlib.h>

#define ST7789_WIDTH   320
#define ST7789_HEIGHT  240

// Експорт прототипів Bit-Bang драйвера дисплея
extern void ST7789_Init(void);
extern void ST7789_Fill_Color(uint16_t color);
extern void ST7789_DrawPixel(uint16_t x, uint16_t y, uint16_t color);
extern void ST7789_DrawFilledRectangle(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
// ФІКС 2: ПОВЕРТАЄМО ПРОПУЩЕНУ КООРДИНАТУ y0 У ПРОТОТИП
extern void ST7789_DrawRectangle(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
extern void ST7789_DrawLine(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color);
extern void ST7789_WriteString(uint16_t x, uint16_t y, const char *str, FontDef font, uint16_t color, uint16_t bgcolor);
extern void ST7789_UpdateTicker(void);

// Захисні прапорці попередніх станів проти стробоскопічного миготіння
static uint8_t prev_screen = 0xFF;
static uint8_t prev_filter = 0xFF;
static uint8_t prev_stage  = 0xFF;

static uint32_t animation_timer = 0;
static uint16_t rtc_refresh_ctr = 0;

/* Далі код функції StartDisplayTask йде без змін... */


void StartDisplayTask(void *argument) {
    extern RTC_HandleTypeDef hrtc;
    RTC_TimeTypeDef sTime = {0};
    RTC_DateTypeDef sDate = {0};

    char time_str[32];
    char text_buffer[64];
    uint8_t rtc_autofix = 0;

    // 1. Апаратний безпечний пуск екрана Waveshare
    ST7789_Init();
    ST7789_Fill_Color(BLACK);

    // 2. Одноразовий рендеринг статичних меж інтерфейсу (Не миготять)
    ST7789_DrawRectangle(0, 0, ST7789_WIDTH, ST7789_HEIGHT, WHITE);
    ST7789_DrawLine(0, 28, ST7789_WIDTH - 1, 28, WHITE);
    ST7789_DrawLine(0, 212, ST7789_WIDTH - 1, 212, WHITE);

    for(;;) {
        animation_timer++;
        rtc_refresh_ctr++;

        /* ------------------------------------------------------------------- */
        /* АПАРАТНЕ ЧИТАННЯ ГОДИННИКА RTC (ФІКС ТАЙМІНГУ: РАЗ НА 450 МС)        */
        /* ------------------------------------------------------------------- */
        if (rtc_refresh_ctr >= 15) {
            rtc_refresh_ctr = 0;
            HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BIN);
            HAL_RTC_GetDate(&hrtc, &sDate, RTC_FORMAT_BIN);

            if (rtc_autofix == 0) {
                rtc_autofix = 1;
                sTime.Hours = 19;   sTime.Minutes = 34; sTime.Seconds = 0;
                sDate.Year = 26;    sDate.Month = RTC_MONTH_JULY; sDate.Date = 17;
                HAL_RTC_SetTime(&hrtc, &sTime, RTC_FORMAT_BIN);
                HAL_RTC_SetDate(&hrtc, &sDate, RTC_FORMAT_BIN);
            }

            sprintf(time_str, "20%02d-07-%02d  %02d:%02d:%02d", sDate.Year, sDate.Date, sTime.Hours, sTime.Minutes, sTime.Seconds);
            ST7789_WriteString(35, 6, time_str, Font_11x18, GREEN, BLACK);
        }

        /* ПЕРЕХІД ДО ДРУГОЇ ЧАСТИНИ КОДУ - КІНЦЕВОГО АВТОМАТУ ЕКРАНІВ */

        /*
         * ====================================================================
         * AVKrobotics - Модуль HMI відображення інтерфейсу ядра M4 (Projekt25)
         * Частина 2: Кінцевий автомат 5 екранів, ПІД-кубики та VU-метры
         * ====================================================================
         */
        uint8_t current_scr = SHARED_DATA->current_screen;

        // Тригер зміни екрана: якщо натиснуто кнопку — чистимо тільки робоче вікно
        if (current_scr != prev_screen) {
            ST7789_DrawFilledRectangle(3, 30, ST7789_WIDTH - 6, 180, BLACK);
            prev_screen = current_scr;
            prev_filter = 0xFF; // Скидаємо прапорець для форсування малювання тексту меню
            prev_stage  = 0xFF; // Скидаємо для оновлення статусів флешки
        }

        switch (current_scr) {
            // === ЕКРАН 1: МЕНЮ ФІЛЬТРИВ + ВАША АКТИВНА ПІД-МНЕМОСХЕМА ===
            case SCREEN_MENU:
                if (SHARED_DATA->menu_filter_idx != prev_filter) {
                    prev_filter = SHARED_DATA->menu_filter_idx;

                    ST7789_WriteString(15, 35, "TASK 1: PID ACTIVE MNEMOSCHEMA", Font_7x10, CYAN, BLACK);

                    // Меню вибору фільтрів точками
                    ST7789_WriteString(35, 55,  "RAW WAV PCM", Font_7x10, (prev_filter == 0) ? GREEN : WHITE, BLACK);
                    ST7789_WriteString(35, 70,  "LOW PASS FILTER", Font_7x10, (prev_filter == 1) ? GREEN : WHITE, BLACK);
                    ST7789_WriteString(35, 85,  "HIGH PASS FILTER", Font_7x10, (prev_filter == 2) ? GREEN : WHITE, BLACK);
                    ST7789_WriteString(35, 100, "NOTCH FILTER 50Hz", Font_7x10, (prev_filter == 3) ? GREEN : WHITE, BLACK);

                    // Малюємо маркер вибору (заповнений кубик 4х4 замість точки)
                    ST7789_DrawFilledRectangle(22, 58,  4, 4, (prev_filter == 0) ? GREEN : BLACK);
                    ST7789_DrawFilledRectangle(22, 73,  4, 4, (prev_filter == 1) ? GREEN : BLACK);
                    ST7789_DrawFilledRectangle(22, 88,  4, 4, (prev_filter == 2) ? GREEN : BLACK);
                    ST7789_DrawFilledRectangle(22, 103, 4, 4, (prev_filter == 3) ? GREEN : BLACK);

                    ST7789_WriteString(15, 120, "SYS: 20 BLOCKS LOADED [5x5]", Font_7x10, WHITE, BLACK);
                    ST7789_WriteString(15, 135, "REGULATOR LOOP STATUS: ACTIVE", Font_7x10, MAGENTA, BLACK);
                }

                // ДИНАМІЧНА ГРАФІКА ПІД (Кубики 5х5) - Малюються безперервно
                for (uint8_t row = 0; row < 4; row++) {
                    for (uint8_t col = 0; row * 5 + col < 20; col++) {
                        uint16_t x_pos = 160 + col * 13;
                        uint16_t y_pos = 55 + row * 11;
                        uint16_t cube_color = ((animation_timer + col) % 5 == 0) ? GREEN : BLUE;
                        ST7789_DrawFilledRectangle(x_pos, y_pos, 5, 5, cube_color);
                    }
                }

                // ДИНАМІЧНА АНІМАЦІЯ ПІД-СТРІЛОК ВЕКТОРА (Рендеринг без шлейфу)
                uint16_t arrow_shift = (animation_timer * 3) % 80;
                for (uint8_t a = 0; a < 3; a++) {
                    uint16_t arrow_x = 15 + a * 95 + arrow_shift;
                    if (arrow_x < 290) {
                        ST7789_DrawFilledRectangle(arrow_x, 160, 10, 4, RED);
                        ST7789_DrawPixel(arrow_x + 10, 162, WHITE);
                    }
                }
                break;

            // === ЕКРАН 2: ЖИВИЙ МОНІТОР ВСІХ 4-Х МІКРОФОНІВ (Key2) ===
            case SCREEN_VUMETER:
                ST7789_WriteString(15, 35, "TASK 2: LIVE 4-CH MIC LEVEL MONITOR", Font_7x10, CYAN, BLACK);
                ST7789_WriteString(15, 50, "MODE: MIC IN -> DAC MAX98357 OUTPUT", Font_7x10, MAGENTA, BLACK);

                // Розрахунок геометрії та рендеринг прогрес-барів з підчищенням чорним кольором
                // 1. Аналоговий мікрофон 1
                uint16_t bar_adc1 = (SHARED_DATA->vu_adc_1 * 220) / 100;
                ST7789_WriteString(15, 70, "ANLG 1:", Font_7x10, GREEN, BLACK);
                ST7789_DrawFilledRectangle(75, 70, bar_adc1, 10, GREEN);
                ST7789_DrawFilledRectangle(75 + bar_adc1, 70, 220 - bar_adc1, 10, BLACK);

                // 2. Аналоговий мікрофон 2
                uint16_t bar_adc2 = (SHARED_DATA->vu_adc_2 * 220) / 100;
                ST7789_WriteString(15, 95, "ANLG 2:", Font_7x10, GREEN, BLACK);
                ST7789_DrawFilledRectangle(75, 95, bar_adc2, 10, GREEN);
                ST7789_DrawFilledRectangle(75 + bar_adc2, 95, 220 - bar_adc2, 10, BLACK);

                // 3. Цифровий MEMS 1 (Лівий)
                uint16_t bar_mems1 = (SHARED_DATA->vu_mems_l * 220) / 100;
                ST7789_WriteString(15, 120, "MEMS L:", Font_7x10, YELLOW, BLACK);
                ST7789_DrawFilledRectangle(75, 120, bar_mems1, 10, YELLOW);
                ST7789_DrawFilledRectangle(75 + bar_mems1, 120, 220 - bar_mems1, 10, BLACK);

                // 4. Цифровий MEMS 2 (Правий)
                uint16_t bar_mems2 = (SHARED_DATA->vu_mems_r * 220) / 100;
                ST7789_WriteString(15, 145, "MEMS R:", Font_7x10, YELLOW, BLACK);
                ST7789_DrawFilledRectangle(75, 145, bar_mems2, 10, YELLOW);
                ST7789_DrawFilledRectangle(75 + bar_mems2, 145, 220 - bar_mems2, 10, BLACK);
                break;

            // === ЕКРАН 3: РЕЖИМ СТОП СИСТЕМИ (Key3) ===
            case SCREEN_STOP:
                ST7789_WriteString(45, 85, "SYSTEM STOPPED", Font_11x18, RED, BLACK);
                ST7789_WriteString(35, 115, "All Audio Streams Halted", Font_7x10, WHITE, BLACK);
                ST7789_WriteString(35, 135, "Press Key1 or Key2 to re-arm", Font_7x10, CYAN, BLACK);
                break;

            // === ЕКРАН 4: ПОТОКОВИЙ ЗАПИС НА USB WAV (Key4) ===
            case SCREEN_RECORD:
                ST7789_WriteString(15, 35, "TASK 4: USB HOST WRITER MODULE", Font_7x10, CYAN, BLACK);

                if (SHARED_DATA->rec_stage != prev_stage) {
                    prev_stage = SHARED_DATA->rec_stage;
                    ST7789_DrawFilledRectangle(15, 60, 290, 65, BLACK); // Локальний клінінг
                }

                if (SHARED_DATA->rec_stage == REC_STAGE_MOUNT) {
                    ST7789_WriteString(15, 65, "STATUS: MOUNTING USB FLASH...", Font_11x18, YELLOW, BLACK);
                }
                else if (SHARED_DATA->rec_stage == REC_STAGE_STREAM) {
                    ST7789_WriteString(15, 65, "STATUS: STREAMING TO DISK", Font_11x18, GREEN, BLACK);

                    sprintf(text_buffer, "FILENAME: %s", SHARED_DATA->current_filename);
                    ST7789_WriteString(15, 105, text_buffer, Font_7x10, WHITE, BLACK);

                    // Анімація червоної миготливої точки запису REC
                    if ((animation_timer % 20) < 10) {
                        ST7789_DrawFilledRectangle(260, 34, 38, 12, RED);
                        ST7789_WriteString(266, 35, "REC", Font_7x10, WHITE, RED);
                    } else {
                        ST7789_DrawFilledRectangle(260, 34, 38, 12, BLACK);
                    }
                }
                break;

            // === ЕКРАН 5: ВІДТВОРЕННЯ ЗАПИСУ З USB НА ЦАП (Синє кнопка) ===
            case SCREEN_PLAYBACK:
                ST7789_WriteString(15, 35, "TASK 5: DECODER WAV PLAYBACK", Font_7x10, CYAN, BLACK);
                ST7789_WriteString(15, 65, "OUTPUT: I2S2 DAC MAX98357", Font_11x18, WHITE, BLACK);

                sprintf(text_buffer, "PLAY FILE: %s", SHARED_DATA->current_filename);
                ST7789_WriteString(15, 110, text_buffer, Font_7x10, GREEN, BLACK);

                // Миготливий маркер анімації програвача
                if ((animation_timer % 16) < 8) {
                    for(uint8_t i = 0; i < 10; i++) {
                        ST7789_DrawLine(250, 140 + i, 250 + i, 145, GREEN);
                        ST7789_DrawLine(250, 150 - i, 250 + i, 145, GREEN);
                    }
                } else {
                    ST7789_DrawFilledRectangle(250, 140, 15, 15, BLACK);
                }
                break;
        }

        /* ------------------------------------------------------------------- */
        /* ПЛАВНЕ ПОПІКСЕЛЬНЕ ОНОВЛЕННЯ СИСТЕМНОГО БІЖУЧОГО РЯДКА             */
        /* ------------------------------------------------------------------- */
        ST7789_UpdateTicker();

        // Стабільний такт FreeRTOS для утримання 30 FPS екрана
        osDelay(30);
    }
}



