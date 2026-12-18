#include <stdio.h>
#include <string.h>
#include "uart_protocol.h"
#include "uart_driver.h"
#include "uart_service.h"

static unsigned tests_run;
static unsigned tests_failed;

#define CHECK(condition) do { \
    tests_run++; \
    if (!(condition)) { \
        tests_failed++; \
        printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
    } \
} while (0)

static uint8_t make_frame(const uart_packet_t *p, uint8_t *frame)
{
    uint8_t i;
    uint8_t crc = uart_crc8_packet(p);
    frame[0] = UART_HEADER_1;
    frame[1] = UART_HEADER_2;
    frame[2] = p->length;
    frame[3] = p->message_id;
    for (i = 0u; i < p->length; i++) {
        frame[4u + i] = p->payload[i];
    }
    frame[4u + p->length] = crc;
    return (uint8_t)(5u + p->length);
}

static uart_parse_result_t feed_frame(uart_parser_t *parser,
                                      const uint8_t *frame,
                                      uint8_t size,
                                      uart_packet_t *out)
{
    uint8_t i;
    uart_parse_result_t result = UART_PARSE_NONE;
    for (i = 0u; i < size; i++) {
        result = uart_parser_feed(parser, frame[i], (uint32_t)i, out);
    }
    return result;
}

static void test_crc_known_vector(void)
{
    
    const uint8_t data[] = "123456789";
    uint8_t crc = 0u;
    size_t i;
    for (i = 0u; i < 9u; i++) {
        crc = uart_crc8_update(crc, data[i]);
    }
    CHECK(crc == 0xF4u);
}

static void test_valid_packet(void)
{
    uart_parser_t parser;
    uart_packet_t input = { .message_id = 0x01u, .length = 3u,
                            .payload = {0x10u, 0x20u, 0x30u} };
    uart_packet_t output = {0};
    uint8_t frame[UART_MAX_PACKET];
    uint8_t size = make_frame(&input, frame);

    uart_parser_init(&parser);
    CHECK(feed_frame(&parser, frame, size, &output) ==
          UART_PARSE_PACKET_READY);
    CHECK(output.message_id == 0x01u);
    CHECK(output.length == 3u);
    CHECK(memcmp(output.payload, input.payload, 3u) == 0);
    CHECK(parser.accepted_packets == 1u);
}

static void test_zero_length_packet(void)
{
    uart_parser_t parser;
    uart_packet_t input = { .message_id = 0x22u, .length = 0u };
    uart_packet_t output = {0};
    uint8_t frame[UART_MAX_PACKET];
    uint8_t size = make_frame(&input, frame);

    uart_parser_init(&parser);
    CHECK(feed_frame(&parser, frame, size, &output) ==
          UART_PARSE_PACKET_READY);
    CHECK(output.length == 0u);
    CHECK(output.message_id == 0x22u);
}

static void test_maximum_payload(void)
{
    uart_parser_t parser;
    uart_packet_t input = { .message_id = 0x7Fu,
                            .length = UART_MAX_PAYLOAD };
    uart_packet_t output = {0};
    uint8_t frame[UART_MAX_PACKET];
    uint8_t i;
    uint8_t size;

    for (i = 0u; i < UART_MAX_PAYLOAD; i++) {
        input.payload[i] = i;
    }
    size = make_frame(&input, frame);
    uart_parser_init(&parser);
    CHECK(feed_frame(&parser, frame, size, &output) ==
          UART_PARSE_PACKET_READY);
    CHECK(output.length == UART_MAX_PAYLOAD);
    CHECK(memcmp(output.payload, input.payload, UART_MAX_PAYLOAD) == 0);
}

static void test_bad_header(void)
{
    uart_parser_t parser;
    uart_packet_t output = {0};
    const uint8_t bytes[] = {0xABu, 0x55u, 0x02u, 0x01u, 0x00u};
    uint8_t i;
    uart_parser_init(&parser);
    for (i = 0u; i < sizeof(bytes); i++) {
        CHECK(uart_parser_feed(&parser, bytes[i], i, &output) ==
              UART_PARSE_NONE);
    }
    CHECK(parser.accepted_packets == 0u);
}

static void test_bad_length(void)
{
    uart_parser_t parser;
    uart_packet_t output = {0};
    uart_parser_init(&parser);
    (void)uart_parser_feed(&parser, UART_HEADER_1, 0u, &output);
    (void)uart_parser_feed(&parser, UART_HEADER_2, 1u, &output);
    CHECK(uart_parser_feed(&parser, UART_MAX_PAYLOAD + 1u, 2u, &output)
          == UART_PARSE_BAD_LENGTH);
    CHECK(parser.bad_length_count == 1u);
}

static void test_bad_crc(void)
{
    uart_parser_t parser;
    uart_packet_t input = { .message_id = 0x01u, .length = 1u,
                            .payload = {0x42u} };
    uart_packet_t output = {0};
    uint8_t frame[UART_MAX_PACKET];
    uint8_t size = make_frame(&input, frame);
    frame[size - 1u] ^= 0xFFu;
    uart_parser_init(&parser);
    CHECK(feed_frame(&parser, frame, size, &output) == UART_PARSE_BAD_CRC);
    CHECK(parser.bad_crc_count == 1u);
}

static void test_timeout(void)
{
    uart_parser_t parser;
    uart_packet_t output = {0};
    uart_parser_init(&parser);
    (void)uart_parser_feed(&parser, UART_HEADER_1, 10u, &output);
    CHECK(uart_parser_check_timeout(&parser, 109u) == UART_PARSE_NONE);
    CHECK(uart_parser_check_timeout(&parser, 110u) == UART_PARSE_TIMEOUT);
    CHECK(parser.timeout_count == 1u);
}

static void test_rx_buffer_fifo_and_empty(void)
{
    uart_rx_buffer_t rx;
    uint8_t value = 0u;
    uart_rx_init(&rx);
    CHECK(!uart_rx_pop(&rx, &value));
    CHECK(uart_rx_push(&rx, 0x11u));
    CHECK(uart_rx_push(&rx, 0x22u));
    CHECK(uart_rx_count(&rx) == 2u);
    CHECK(uart_rx_pop(&rx, &value) && value == 0x11u);
    CHECK(uart_rx_pop(&rx, &value) && value == 0x22u);
    CHECK(!uart_rx_pop(&rx, &value));
}

static void test_rx_buffer_overflow(void)
{
    uart_rx_buffer_t rx;
    uint16_t i;
    uart_rx_init(&rx);
    for (i = 0u; i < UART_RX_BUFFER_SIZE - 1u; i++) {
        CHECK(uart_rx_push(&rx, (uint8_t)i));
    }
    CHECK(!uart_rx_push(&rx, 0xEEu));
    CHECK(rx.overflow_count == 1u);
    CHECK(uart_rx_count(&rx) == UART_RX_BUFFER_SIZE - 1u);
}

static void test_service_end_to_end(void)
{
    uart_service_t service;
    uart_packet_t input = { .message_id = 0x33u, .length = 2u,
                            .payload = {0xA1u, 0xB2u} };
    uart_packet_t output = {0};
    uint8_t frame[UART_MAX_PACKET];
    uint8_t size = make_frame(&input, frame);
    uint8_t i;

    uart_service_init(&service);
    for (i = 0u; i < size; i++) {
        uart_service_receive_isr(&service, frame[i]);
    }
    CHECK(uart_service_process(&service, 20u, &output));
    CHECK(output.message_id == 0x33u);
    CHECK(output.length == 2u);
    CHECK(service.packets_ready == 1u);
}

int main(void)
{
    test_crc_known_vector();
    test_valid_packet();
    test_zero_length_packet();
    test_maximum_payload();
    test_bad_header();
    test_bad_length();
    test_bad_crc();
    test_timeout();
    test_rx_buffer_fifo_and_empty();
    test_rx_buffer_overflow();
    test_service_end_to_end();

    printf("\nTests run: %u | Failed: %u | Passed: %u\n",
           tests_run, tests_failed, tests_run - tests_failed);
    return (tests_failed == 0u) ? 0 : 1;
}
