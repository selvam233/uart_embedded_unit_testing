#include "uart_driver.h"

void uart_rx_init(uart_rx_buffer_t *rx)
{
    if (rx == 0) {
        return;
    }
    rx->head = 0u;
    rx->tail = 0u;
    rx->overflow_count = 0u;
}

bool uart_rx_push(uart_rx_buffer_t *rx, uint8_t byte)
{
    uint16_t next;

    if (rx == 0) {
        return false;
    }

    next = (uint16_t)((rx->head + 1u) % UART_RX_BUFFER_SIZE);
    if (next == rx->tail) {
        rx->overflow_count++;
        return false;
    }

    rx->data[rx->head] = byte;
    rx->head = next;
    return true;
}

bool uart_rx_pop(uart_rx_buffer_t *rx, uint8_t *byte)
{
    if (rx == 0 || byte == 0 || rx->head == rx->tail) {
        return false;
    }

    *byte = rx->data[rx->tail];
    rx->tail = (uint16_t)((rx->tail + 1u) % UART_RX_BUFFER_SIZE);
    return true;
}

uint16_t uart_rx_count(const uart_rx_buffer_t *rx)
{
    if (rx == 0) {
        return 0u;
    }
    return (uint16_t)((rx->head + UART_RX_BUFFER_SIZE - rx->tail)
                      % UART_RX_BUFFER_SIZE);
}
