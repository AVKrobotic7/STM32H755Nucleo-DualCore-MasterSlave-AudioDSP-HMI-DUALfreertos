/*
 * task_keyboard.c
 *
 *  Created on: 6 вер. 2026 р.
 *      Author: Fujitsu_PC
 */


#include "task_keyboard.h"
#include "shared_space.h"
#include "cmsis_os2.h"
#include <string.h>

/**
  * @brief  Апаратне зчитування стану фізичних кнопок PG10 - PG13
  *         Повертає 1, якщо кнопку натиснуто (рівень притиснутий до GND)
  */
static uint8_t Read_Hardware_Key(uint8_t key_num) {
    switch(key_num) {
        case 1:
            return (HAL_GPIO_ReadPin(key1_GPIO_Port, key1_Pin) == GPIO_PIN_RESET);
        case 2:
            return (HAL_GPIO_ReadPin(key2_GPIO_Port, key2_Pin) == GPIO_PIN_RESET);
        case 3:
            return (HAL_GPIO_ReadPin(key3_GPIO_Port, key3_Pin) == GPIO_PIN_RESET);
        case 4:
            return (HAL_GPIO_ReadPin(key4_GPIO_Port, key4_Pin) == GPIO_PIN_RESET);
        default:
            return 0;
    }
}

/**
  * @brief  Головна задача FreeRTOS для обробки кнопок клавіатури на ядрі M4.
  */
void StartKeyboardTask(void *argument) {
    (void)argument;

    // Масиви станів для 4-х кнопок (індекси 1..4)
    uint8_t key_pressed[5] = {0};
    uint8_t key_counters[5] = {0};

    for(;;) {
        for(uint8_t k = 1; k <= 4; k++) {
            if (Read_Hardware_Key(k)) {
                key_counters[k]++;

                // Якщо кнопка утримується стабільно 40 мс (2 цикли по 20 мс)
                if (key_counters[k] >= 2 && key_pressed[k] == 0) {
                    key_pressed[k] = 1; // Фіксуємо натискання (захист від автоповтору)

                    /* --- КІНЦЕВИЙ АВТОМАТ ОБРОБКИ КОМАНД --- */
                    switch(k) {
                        case 1: // KEY 1 (PG10): Гортання екранів по колу
                            SHARED_DATA->current_screen++;
                            if (SHARED_DATA->current_screen > SCREEN_PLAYBACK) {
                                SHARED_DATA->current_screen = SCREEN_MENU;
                            }
                            break;

                        case 2: // KEY 2 (PG11): ЗАПИС (Перехід на Екран 4 + стадія для М7)
                            SHARED_DATA->current_screen = SCREEN_RECORD;
                            SHARED_DATA->rec_stage = REC_STAGE_MOUNT;

                            // Безпечне копіювання імені файлу у спільну пам'ять
                            strcpy((char *)SHARED_DATA->current_filename, "REC001.WAV");
                            break;

                        case 3: // KEY 3 (PG12): СТОП (Перехід на Екран 3 + скидання стадій)
                            SHARED_DATA->current_screen = SCREEN_STOP;
                            SHARED_DATA->rec_stage = REC_STAGE_IDLE;
                            break;

                        case 4: // KEY 4 (PG13): ВІДТВОРЕННЯ (Перехід на Екран 5)
                            SHARED_DATA->current_screen = SCREEN_PLAYBACK;
                            break;
                    }
                }
            } else {
                // Кнопку відпустили — скидаємо лічильники
                key_counters[k] = 0;
                key_pressed[k] = 0;
            }
        }

        osDelay(20); // Стабільний крок опитування для придушення антибрязкоту
    }
}
