/*
 * shared_space.h
 *
 *  Created on: 6 вер. 2026 р.
 *      Author: Fujitsu_PC
 */

#ifndef SHARED_SPACE_H_
#define SHARED_SPACE_H_

#include <stdint.h>

/* Визначення констант для кінцевого автомата екранів */
#define SCREEN_MENU         0
#define SCREEN_VUMETER      1
#define SCREEN_STOP         2
#define SCREEN_RECORD       3
#define SCREEN_PLAYBACK     4

/* Стадії роботи модуля запису */
#define REC_STAGE_IDLE      0
#define REC_STAGE_MOUNT     1
#define REC_STAGE_RECORDING  2
#define REC_STAGE_STREAM     3

/* Структура спільної пам'яті в домені D3 (SRAM4) */
typedef struct {
    /* Керування інтерфейсом та станом */
    volatile uint8_t  current_screen;     // Поточний активний екран
    volatile uint8_t  rec_stage;          // Стадія запису звуку на USB
    volatile uint8_t  menu_filter_idx;    // Індекс фільтра меню

    /* ВИПРАВЛЕНО: Перетворюємо змінну на фіксований текстовий масив для безпечної роботи strcpy() та sprintf() */
    volatile char     current_filename[32];

    /* Живі рівні звуку мікрофонів (заповнює М7, зчитує М4) */
    volatile uint16_t vu_adc_1;           // Аналоговий мікрофон 1 (MAX4466)
    volatile uint16_t vu_adc_2;           // Аналоговий мікрофон 2 (MAX4466)
    volatile uint16_t vu_mems_l;          // MEMS мікрофон Left (INMP441)
    volatile uint16_t vu_mems_r;          // MEMS мікрофон Right (INMP441)

    /* Годинник RTC (М7 зчитує залізо і пише сюди, М4 лише виводить) */
    volatile uint8_t  rtc_hours;
    volatile uint8_t  rtc_minutes;
    volatile uint8_t  rtc_seconds;
    volatile uint8_t  rtc_year;
    volatile uint8_t  rtc_date;
} SharedData_t;

/* Глобальний макрос-вказівник на фіксовану адресу пам'яті SRAM4 */
#define SHARED_DATA ((SharedData_t *)0x38000000)

#endif /* SHARED_SPACE_H_ */
