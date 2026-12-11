/**
 ******************************************************************************
 * @file           : ringbuf.c
 * @brief          :
 ******************************************************************************
*/
#include "servo.h"

servo_error_code_t servo_set_target_angle(servo_t *s, uint8_t angle)
{
    if (angle > 180U) {
        angle = 180U;
    }
    s->target_angle = angle;
    return SERVO_OK;
}

servo_error_code_t servo_update(servo_t *s, uint32_t now_ms)
{
    if (s->current_angle == s->target_angle) {
        return SERVO_ANGLE_SET;
    }

    if ((now_ms - s->last_step_ms) >= s->step_interval_ms) {
        s->last_step_ms = now_ms;

        if (s->current_angle < s->target_angle) {
            s->current_angle++;
        } else {
            s->current_angle--;
        }

        uint32_t pulse_us = SERVO_LOWER_CYCLE + ((uint32_t)s->current_angle * (SERVO_UPPER_CYCLE - SERVO_LOWER_CYCLE)) / 180U;
        __HAL_TIM_SET_COMPARE(s->htim, s->channel, pulse_us);
        return SERVO_ANGLE_UPDATE;
    }
    
    return SERVO_MOVING;
}