#ifndef UART_SERVICE_H
#define UART_SERVICE_H

#include <stdint.h>
#include "uart_driver.h"

typedef struct {
    uart_rx_buffer_t rx;
    uart_parser_t parser;
    uint32_t packets_ready;
    uint32_t rejected_packets;
} uart_service_t;

void uart_service_init(uart_service_t *service);
void uart_service_receive_isr(uart_service_t *service, uint8_t byte);
bool uart_service_process(uart_service_t *service, uint32_t now_ms,
                          uart_packet_t *output);
void uart_service_poll_timeout(uart_service_t *service, uint32_t now_ms);

#endif
