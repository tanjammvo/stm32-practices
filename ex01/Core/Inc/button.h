/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : button.h
  * @brief          : 
  ******************************************************************************
  * @attention
  *
  *
  ******************************************************************************
  */
/* USER CODE END Header */
#ifndef __BUTTON_H__
#define __BUTTON_H__

#ifdef __cplusplus
extern "C" {
#endif


/* Includes ------------------------------------------------------------------*/
#include "stm32g4xx_hal.h"
#include "gpio.h"

#define DEBOUNCE_MS 50
#define SHORT_PRESS_DURATION_MS 300
#define PRESS_DURATION_TIMEOUT_MS 1500
#define DOUBLE_PRESS_INTERVAL_MS 200

typedef enum{
  NO_PRESS,
  SHORT_PRESS,
  LONG_PRESS,
  DOUBLE_PRESS,
  PRESS_TIMEOUT
} button_press_type_t;

typedef enum {
  BUTTON_STATE_IDLE,
  BUTTON_STATE_FIRST_PRESS,
  BUTTON_STATE_WAIT_SECOND_PRESS,
  BUTTON_STATE_SECOND_PRESS,
  BUTTON_STATE_TIMEOUT_WAIT_RELEASE
} button_state_t;

typedef struct {
  GPIO_TypeDef *GPIOx;
  uint16_t GPIO_Pin;
  GPIO_PinState released_state;
  GPIO_PinState stable_state;
  GPIO_PinState candidate_state;
  uint32_t candidate_since;
  uint32_t press_started;
  uint32_t first_release_tick;
  button_state_t state;
} button_t;

void button_init(button_t *button, GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin,
                 GPIO_PinState released_state);

button_press_type_t button_poll(button_t *button);


#ifdef __cplusplus
}
#endif

#endif /* __BUTTON_H__ */