/*
 * melody.h
 *
 *  Created on: 6 вер. 2026 р.
 *      Author: Fujitsu_PC
 */

#ifndef MELODY_H_
#define MELODY_H_

#include <stdint.h>

#define MELODY_LENGTH 7

/* Частоти нот першої октави в Герцах (Hz) */
#define NOTE_C4  261  // До
#define NOTE_D4  294  // Ре
#define NOTE_E4  329  // Ми
#define NOTE_F4  349  // Фа
#define NOTE_G4  392  // Соль
#define NOTE_A4  440  // Ля
#define NOTE_B4  493  // Си

/* Структура для опису однієї ноти мелодії */
typedef struct {
    uint32_t frequency; // Частота ноти в Гц
    uint32_t duration;  // Тривалість ноти в мілісекундах (мс)
} Note_t;

/* Експортуємо масив мелодії */
extern const Note_t MyMelody[MELODY_LENGTH];

/* Прототип функції генерації звукового буфера */
void MELODY_Generate_Tone(uint32_t frequency, int16_t *buffer, uint16_t samples, uint32_t sample_rate);

#endif /* MELODY_H_ */
