/*
 * Common/Inc/shared_space.h
 * Спільний інтерфейс пам'яті в некешованій області SRAM4 (0x38000000)
 * Проєкт: Projekt97 (AVKrobotics 2026)
 */

#ifndef SHARED_SPACE_H_
#define SHARED_SPACE_H_

#include <stdint.h>

// Визначення ідентифікаторів екранів меню (Синхронізовано з HMI М4)
#define SCREEN_MENU      0  // 1-й екран: Стартовий / Живий VU-метр мікрофонів
#define SCREEN_VUMETER   1  // 2-й екран: Живий VU-Meter (4 мікрофони) + MIC IN
#define SCREEN_STOP      2  // 3-й екран: Режим СТОП / Зупинка всіх потоків
#define SCREEN_RECORD    3  // 4-й екран: Потоковий запис звуку на USB (.wav)
#define SCREEN_PLAYBACK  4  // 5-й екран: Відтворення файлу з USB через ЦАП

// Етапи запису на USB флешку (Передає М7 -> Відображає М4)
#define REC_STAGE_IDLE   0
#define REC_STAGE_MOUNT  1
#define REC_STAGE_STREAM 2

/**
 * @brief Головна монолітна структура міжядерного обміну даними.
 *        Розміщується в області пам'яті SRAM4, яка не використовує D-Cache,
 *        що повністю унеможливлює розсинхронізацію прапорців.
 */
typedef struct {
    // Навігація та прапорці станів кінцевого автомата (Керує CM4)
    volatile uint8_t  current_screen;
    volatile uint8_t  menu_filter_idx;   // Поточний вибраний фільтр точками (0..3)
    volatile uint8_t  rec_stage;         // Поточний апаратний етап (MOUNT, STREAM)

    // Дані для відображення динамічного VU-Meter (Розраховує CM7 -> Малює CM4)
    volatile uint8_t  vu_mems_l;         // Цифровий MEMS INMP441 Лівий (%)
    volatile uint8_t  vu_mems_r;         // Цифровий MEMS INMP441 Правий (%)
    volatile uint8_t  vu_adc_1;          // Аналоговий мікрофон MAX4466 Канал 1 (%)
    volatile uint8_t  vu_adc_2;          // Аналоговий мікрофон MAX4466 Канал 2 (%)

    // Асинхронні командні прапорці міжядерної взаємодії (CM4 виставляє -> CM7 обробляє)
    volatile uint8_t  cmd_record_start;   // 1 - Команда М7 почати запис файлу
    volatile uint8_t  cmd_record_stop;    // 1 - Команда М7 припинити запис і зберегти FAT
    volatile uint8_t  cmd_playback_start; // 1 - Команда М7 відкрити файл і запустити ЦАП
    volatile uint8_t  cmd_playback_stop;  // 1 - Команда М7 зупинити DMA плеєра

    // 🟢 ВІДНОВЛЕНО ТА ЗАФІКСОВАНО: Рядок стану для безпечного передавання імені файлу.
    // Захищає пам'ять від Memory Access Overrun під час роботи функцій sprintf/strcpy!
    char current_filename[32];
} SharedData_t;

// Покажчик на жорстку фіксовану адресу шини в SRAM4
#define SHARED_DATA ((SharedData_t *)0x38000000)

#endif /* SHARED_SPACE_H_ */
