#ifndef UART_PROTOCOL_H
#define UART_PROTOCOL_H

#include <stdbool.h>
#include <stdint.h>

#define UART_HEADER_1       0xAAu
#define UART_HEADER_2       0x55u
#define UART_MAX_PAYLOAD    32u
#define UART_MAX_PACKET     (2u + 1u + 1u + UART_MAX_PAYLOAD + 1u)
#define UART_TIMEOUT_MS     100u

typedef struct {
    uint8_t message_id;
    uint8_t length;
    uint8_t payload[UART_MAX_PAYLOAD];
} uart_packet_t;

typedef enum {
    UART_PARSE_NONE = 0,
    UART_PARSE_PACKET_READY,
    UART_PARSE_BAD_LENGTH,
    UART_PARSE_BAD_CRC,
    UART_PARSE_TIMEOUT
} uart_parse_result_t;

typedef enum {
    UART_STATE_WAIT_HEADER_1 = 0,
    UART_STATE_WAIT_HEADER_2,
    UART_STATE_WAIT_LENGTH,
    UART_STATE_WAIT_MESSAGE_ID,
    UART_STATE_WAIT_PAYLOAD,
    UART_STATE_WAIT_CRC
} uart_parser_state_t;

typedef struct {
    uart_parser_state_t state;
    uart_packet_t packet;
    uint8_t packet_index;
    uint8_t crc_received;
    uint8_t crc_calculated;
    uint32_t last_byte_time_ms;
    bool has_started_packet;
    uint32_t accepted_packets;
    uint32_t bad_length_count;
    uint32_t bad_crc_count;
    uint32_t timeout_count;
} uart_parser_t;

uint8_t uart_crc8_update(uint8_t crc, uint8_t data);
uint8_t uart_crc8_packet(const uart_packet_t *packet);
void uart_parser_init(uart_parser_t *parser);
uart_parse_result_t uart_parser_feed(
    uart_parser_t *parser,
    uint8_t byte,
    uint32_t now_ms,
    uart_packet_t *output
);
uart_parse_result_t uart_parser_check_timeout(
    uart_parser_t *parser,
    uint32_t now_ms
);

#endif
