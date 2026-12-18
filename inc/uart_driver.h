#ifndef UART_DRIVER_H
#define UART_DRIVER_H

#include <stdbool.h>
#include <stdint.h>
#include "uart_protocol.h"

#define UART_RX_BUFFER_SIZE 64u

typedef struct {
    uint8_t data[UART_RX_BUFFER_SIZE];
    volatile uint16_t head;
    volatile uint16_t tail;
    uint32_t overflow_count;
} uart_rx_buffer_t;

void uart_rx_init(uart_rx_buffer_t *rx);
bool uart_rx_push(uart_rx_buffer_t *rx, uint8_t byte);
bool uart_rx_pop(uart_rx_buffer_t *rx, uint8_t *byte);
uint16_t uart_rx_count(const uart_rx_buffer_t *rx);

#endif
