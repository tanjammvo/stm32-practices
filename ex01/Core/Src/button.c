/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : button.c
  * @brief          : 
  ******************************************************************************
  * @attention
  *
  *
  ******************************************************************************
  */
/* USER CODE END Header */
#include "button.h"
#include "stm32g4xx_hal.h"
#include "stm32g4xx_hal_gpio.h"
#include <stdint.h>
#include <stdbool.h>

void button_init(button_t *button, GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin,
                 GPIO_PinState released_state)
{
    button->GPIOx = GPIOx;
    button->GPIO_Pin = GPIO_Pin;
    button->released_state = released_state;
    button->stable_state = released_state;
    button->candidate_state = HAL_GPIO_ReadPin(GPIOx, GPIO_Pin);
    button->candidate_since = HAL_GetTick();
    button->press_started = 0;
    button->first_release_tick = 0;
    button->state = BUTTON_STATE_IDLE;
}

button_press_type_t button_poll(button_t *button)
{
    uint32_t now = HAL_GetTick();
    GPIO_PinState reading = HAL_GPIO_ReadPin(button->GPIOx, button->GPIO_Pin);
    bool state_changed = false;

    if (reading != button->candidate_state) {
        button->candidate_state = reading;
        button->candidate_since = now;
    }

    if (button->candidate_state != button->stable_state &&
        (uint32_t)(now - button->candidate_since) >= DEBOUNCE_MS) {
        button->stable_state = button->candidate_state;
        state_changed = true;
    }

    if (state_changed) {
        switch (button->state) {
        case BUTTON_STATE_IDLE:
            if (button->stable_state != button->released_state) {
                button->press_started = button->candidate_since;
                button->state = BUTTON_STATE_FIRST_PRESS;
            }
            break;

        case BUTTON_STATE_FIRST_PRESS:
            if (button->stable_state == button->released_state) {
                uint32_t press_duration =
                    button->candidate_since - button->press_started;

                if (press_duration >= PRESS_DURATION_TIMEOUT_MS) {
                    button->state = BUTTON_STATE_IDLE;
                    return PRESS_TIMEOUT;
                }
                if (press_duration > SHORT_PRESS_DURATION_MS) {
                    button->state = BUTTON_STATE_IDLE;
                    return LONG_PRESS;
                }

                button->first_release_tick = button->candidate_since;
                button->state = BUTTON_STATE_WAIT_SECOND_PRESS;
            }
            break;

        case BUTTON_STATE_WAIT_SECOND_PRESS:
            if (button->stable_state != button->released_state) {
                button->press_started = button->candidate_since;
                if ((uint32_t)(button->candidate_since -
                               button->first_release_tick) <=
                    DOUBLE_PRESS_INTERVAL_MS) {
                    button->state = BUTTON_STATE_SECOND_PRESS;
                } else {
                    button->state = BUTTON_STATE_FIRST_PRESS;
                    return SHORT_PRESS;
                }
            }
            break;

        case BUTTON_STATE_SECOND_PRESS:
            if (button->stable_state == button->released_state) {
                uint32_t press_duration =
                    button->candidate_since - button->press_started;

                button->state = BUTTON_STATE_IDLE;
                if (press_duration >= PRESS_DURATION_TIMEOUT_MS) {
                    return PRESS_TIMEOUT;
                }
                if (press_duration > SHORT_PRESS_DURATION_MS) {
                    return LONG_PRESS;
                }
                return DOUBLE_PRESS;
            }
            break;

        case BUTTON_STATE_TIMEOUT_WAIT_RELEASE:
            if (button->stable_state == button->released_state) {
                button->state = BUTTON_STATE_IDLE;
            }
            break;
        }
    }

    if (button->state == BUTTON_STATE_FIRST_PRESS &&
        button->candidate_state != button->released_state &&
        (uint32_t)(now - button->press_started) >=
            PRESS_DURATION_TIMEOUT_MS) {
        button->state = BUTTON_STATE_TIMEOUT_WAIT_RELEASE;
        return PRESS_TIMEOUT;
    }

    if (button->state == BUTTON_STATE_SECOND_PRESS &&
        button->candidate_state != button->released_state &&
        (uint32_t)(now - button->press_started) >=
            PRESS_DURATION_TIMEOUT_MS) {
        button->state = BUTTON_STATE_TIMEOUT_WAIT_RELEASE;
        return PRESS_TIMEOUT;
    }

    if (button->state == BUTTON_STATE_WAIT_SECOND_PRESS &&
        button->candidate_state == button->released_state &&
        (uint32_t)(now - button->first_release_tick) >=
            DOUBLE_PRESS_INTERVAL_MS) {
        button->state = BUTTON_STATE_IDLE;
        return SHORT_PRESS;
    }

    return NO_PRESS;
}