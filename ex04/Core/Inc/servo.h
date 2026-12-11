/**
 ******************************************************************************
 * @file           : ringbuf.c
 * @brief          :
 ******************************************************************************
*/

#ifndef __SERVO_H__
#define __SERVO_H__


#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include "stm32g4xx_hal.h"

#define SERVO_LOWER_CYCLE   500U
#define SERVO_UPPER_CYCLE   2500U

typedef enum {
    SERVO_OK,
    SERVO_ANGLE_SET,
    SERVO_MOVING,
    SERVO_ANGLE_UPDATE,
    SERVO_ERROR = -1
} servo_error_code_t;

typedef struct {
    TIM_HandleTypeDef *htim;
    uint32_t channel;
    uint8_t current_angle;
    uint8_t target_angle;
    uint32_t last_step_ms;
    uint32_t step_interval_ms;
} servo_t;

servo_error_code_t servo_set_target_angle(servo_t *s, uint8_t angle);

servo_error_code_t servo_update(servo_t *s, uint32_t now_ms);


#ifdef __cplusplus
}
#endif
#endif /*__ SERVO_H__ */