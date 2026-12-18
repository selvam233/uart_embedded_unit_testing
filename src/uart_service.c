#include "uart_service.h"

void uart_service_init(uart_service_t *service)
{
    if (service == 0) {
        return;
    }
    uart_rx_init(&service->rx);
    uart_parser_init(&service->parser);
    service->packets_ready = 0u;
    service->rejected_packets = 0u;
}


void uart_service_receive_isr(uart_service_t *service, uint8_t byte)
{
    if (service != 0) {
        (void)uart_rx_push(&service->rx, byte);
    }
}

bool uart_service_process(uart_service_t *service, uint32_t now_ms,
                          uart_packet_t *output)
{
    uint8_t byte;
    uart_parse_result_t result;

    if (service == 0 || output == 0) {
        return false;
    }

    while (uart_rx_pop(&service->rx, &byte)) {
        result = uart_parser_feed(&service->parser, byte, now_ms, output);
        if (result == UART_PARSE_PACKET_READY) {
            service->packets_ready++;
            return true;
        }
        if (result == UART_PARSE_BAD_CRC ||
            result == UART_PARSE_BAD_LENGTH) {
            service->rejected_packets++;
        }
    }
    return false;
}

void uart_service_poll_timeout(uart_service_t *service, uint32_t now_ms)
{
    if (service != 0 &&
        uart_parser_check_timeout(&service->parser, now_ms) ==
        UART_PARSE_TIMEOUT) {
        service->rejected_packets++;
    }
}
