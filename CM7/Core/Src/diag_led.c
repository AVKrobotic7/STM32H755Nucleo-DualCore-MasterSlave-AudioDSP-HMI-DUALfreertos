#include "diag_led.h"

/**
  * @brief  Безконфліктна ініціалізація світлодіодної лінійки BTE18-10
  */
void DIAG_LED_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    /* 1. Активуємо тактування периферії Порту E */
    __HAL_RCC_GPIOE_CLK_ENABLE();

    /* 2. Конфігурація пінів у режим високоскоростного Push-Pull виходу */
    GPIO_InitStruct.Pin   = DIAG_PE0_PIN | DIAG_PE2_8_PINS;
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    
    HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

    /* 3. Безпечний скид фонових світлодіодів (Окрім Шаг 0 / PE2, який вже горить!) */
    GPIOE->BSRR = ((uint32_t)GPIO_PIN_0 << 16U); // Гасимо аварійний PE0

    // Гасимо строго робочі піни етапів PE3 - PE8 (маска зсуву старших регістрів скидання)
    GPIOE->BSRR = (uint32_t)(GPIO_PIN_3 | GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7 | GPIO_PIN_8) << 16U;
}
