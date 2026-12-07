/**
 ******************************************************************************
 * @file           : ringbuf.c
 * @brief          :
 ******************************************************************************
*/

#include "ringbuf.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>



/**
  * @brief  
  * @retval 
  */
spsc_error_t spsc_consume(spsc_t *spsc, uint8_t *outdata){

    uint32_t data_len = 0;
    uint32_t used = 0;
    uint32_t new_head = spsc->buffer_size;
    

    // Check if there is enough space to write data
    if (spsc->head <= spsc->tail)
        used = spsc->tail - spsc->head;
    else
        used = spsc->buffer_size - spsc->head + spsc->tail;

    if (used == 0)
        return SPSC_BUFFER_EMPTY;

    
    for (size_t i = spsc->head; i < spsc->buffer_size; i++){

        outdata[data_len++] = spsc->buffer[i];

        if(spsc->buffer[i] == '\0'){
            new_head = i == spsc->buffer_size - 1 ? 0 : i + 1;
            break;
        }
    }

    if (new_head == spsc->buffer_size){
        for (size_t i = 0; i < spsc->head; i++) {

            outdata[data_len++] = spsc->buffer[i];

            if(spsc->buffer[i] == '\0'){
                new_head = i + 1;
                break;
            }
        }
    }

    spsc->head = new_head;
    return SPSC_OK;
}


/**
  * @brief  
  * @retval 
  */
spsc_error_t spsc_produce(spsc_t *spsc, uint8_t *intdata){

    uint32_t data_len = strlen((const char*)intdata) + 1;
    uint32_t new_index = spsc->tail + data_len;
    uint32_t new_tail = new_index % spsc->buffer_size;

    uint32_t used;
    uint32_t free;
    
    // Check if there is enough space to write data
    if (spsc->head <= spsc->tail)
        used = spsc->tail - spsc->head;
    else
        used = spsc->buffer_size - spsc->head + spsc->tail;

    free = spsc->buffer_size - 1 - used;

    if (data_len > free)
        return SPSC_BUFFER_OVERFLOW;

    // copy the data to the buffer
    if (spsc->buffer_size >= new_index){
        memcpy(spsc->buffer + spsc->tail,
             intdata,
             data_len);
    }
    else{
        memcpy(spsc->buffer + spsc->tail,
             intdata + 0,
             spsc->buffer_size - spsc->tail);

        memcpy(spsc->buffer + 0,
             intdata + spsc->buffer_size - spsc->tail,
             data_len - (spsc->buffer_size - spsc->tail));

    }

    spsc->tail = new_tail;
    return SPSC_OK;
}