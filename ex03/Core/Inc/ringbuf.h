/**
 ******************************************************************************
 * @file           : ringbuf.h
 * @brief          :
 ******************************************************************************
*/

#ifndef __RINGBUF_H__
#define __RINGBUF_H__

#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>


typedef struct {
    uint8_t *buffer;
    uint32_t buffer_size;
    uint32_t head;
    uint32_t tail;
} spsc_t;

typedef enum{
    SPSC_OK,
    SPSC_BUFFER_EMPTY,
    SPSC_BUFFER_OVERFLOW
} spsc_error_t;

spsc_error_t spsc_consume(spsc_t *spsc, uint8_t *outdata);
spsc_error_t spsc_produce(spsc_t *spsc, uint8_t *intdata);



#ifdef __cplusplus
}
#endif
#endif /*__RINGBUF_H__*/