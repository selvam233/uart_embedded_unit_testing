#include "uart_protocol.h"
#include <stddef.h>

uint8_t uart_crc8_update(uint8_t crc, uint8_t data)
{
    uint8_t bit;

    crc ^= data;
    for (bit = 0u; bit < 8u; bit++) {
        if ((crc & 0x80u) != 0u) {
            crc = (uint8_t)((crc << 1u) ^ 0x07u);
        } else {
            crc = (uint8_t)(crc << 1u);
        }
    }
    return crc;
}

uint8_t uart_crc8_packet(const uart_packet_t *packet)
{
    uint8_t crc = 0u;
    uint8_t i;

    if (packet == NULL || packet->length > UART_MAX_PAYLOAD) {
        return 0u;
    }

    crc = uart_crc8_update(crc, packet->length);
    crc = uart_crc8_update(crc, packet->message_id);

    for (i = 0u; i < packet->length; i++) {
        crc = uart_crc8_update(crc, packet->payload[i]);
    }
    return crc;
}

void uart_parser_init(uart_parser_t *parser)
{
    uint8_t i;

    if (parser == NULL) {
        return;
    }

    parser->state = UART_STATE_WAIT_HEADER_1;
    parser->packet.message_id = 0u;
    parser->packet.length = 0u;
    for (i = 0u; i < UART_MAX_PAYLOAD; i++) {
        parser->packet.payload[i] = 0u;
    }
    parser->packet_index = 0u;
    parser->crc_received = 0u;
    parser->crc_calculated = 0u;
    parser->last_byte_time_ms = 0u;
    parser->has_started_packet = false;
    parser->accepted_packets = 0u;
    parser->bad_length_count = 0u;
    parser->bad_crc_count = 0u;
    parser->timeout_count = 0u;
}

static void parser_reset(uart_parser_t *parser)
{
    parser->state = UART_STATE_WAIT_HEADER_1;
    parser->packet.length = 0u;
    parser->packet_index = 0u;
    parser->crc_received = 0u;
    parser->crc_calculated = 0u;
    parser->has_started_packet = false;
}

uart_parse_result_t uart_parser_check_timeout(uart_parser_t *parser,
                                               uint32_t now_ms)
{
    if (parser == NULL) {
        return UART_PARSE_NONE;
    }

    if (parser->has_started_packet &&
        (uint32_t)(now_ms - parser->last_byte_time_ms) >= UART_TIMEOUT_MS) {
        parser_reset(parser);
        parser->timeout_count++;
        return UART_PARSE_TIMEOUT;
    }
    return UART_PARSE_NONE;
}

uart_parse_result_t uart_parser_feed(uart_parser_t *parser,
                                     uint8_t byte,
                                     uint32_t now_ms,
                                     uart_packet_t *output)
{
    uart_parse_result_t timeout_result;

    if (parser == NULL || output == NULL) {
        return UART_PARSE_NONE;
    }

    timeout_result = uart_parser_check_timeout(parser, now_ms);
    (void)timeout_result;
    parser->last_byte_time_ms = now_ms;

    switch (parser->state) {
    case UART_STATE_WAIT_HEADER_1:
        if (byte == UART_HEADER_1) {
            parser->state = UART_STATE_WAIT_HEADER_2;
            parser->has_started_packet = true;
        }
        break;

    case UART_STATE_WAIT_HEADER_2:
        if (byte == UART_HEADER_2) {
            parser->state = UART_STATE_WAIT_LENGTH;
        } else if (byte == UART_HEADER_1) {
            /* A repeated first header byte may begin a new frame. */
            parser->state = UART_STATE_WAIT_HEADER_2;
        } else {
            parser_reset(parser);
        }
        break;

    case UART_STATE_WAIT_LENGTH:
        if (byte > UART_MAX_PAYLOAD) {
            parser->bad_length_count++;
            parser_reset(parser);
            return UART_PARSE_BAD_LENGTH;
        }
        parser->packet.length = byte;
        parser->packet_index = 0u;
        parser->crc_calculated = uart_crc8_update(0u, byte);
        parser->state = UART_STATE_WAIT_MESSAGE_ID;
        break;

    case UART_STATE_WAIT_MESSAGE_ID:
        parser->packet.message_id = byte;
        parser->crc_calculated = uart_crc8_update(parser->crc_calculated, byte);
        parser->state = (parser->packet.length == 0u)
                      ? UART_STATE_WAIT_CRC : UART_STATE_WAIT_PAYLOAD;
        break;

    case UART_STATE_WAIT_PAYLOAD:
        parser->packet.payload[parser->packet_index] = byte;
        parser->crc_calculated = uart_crc8_update(parser->crc_calculated, byte);
        parser->packet_index++;
        if (parser->packet_index >= parser->packet.length) {
            parser->state = UART_STATE_WAIT_CRC;
        }
        break;

    case UART_STATE_WAIT_CRC:
        parser->crc_received = byte;
        if (parser->crc_received == parser->crc_calculated) {
            *output = parser->packet;
            parser->accepted_packets++;
            parser_reset(parser);
            return UART_PARSE_PACKET_READY;
        }
        parser->bad_crc_count++;
        parser_reset(parser);
        return UART_PARSE_BAD_CRC;

    default:
        parser_reset(parser);
        break;
    }

    return UART_PARSE_NONE;
}
