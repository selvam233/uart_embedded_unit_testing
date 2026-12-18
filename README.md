# UART Communication Protocol & Error Detection (Embedded C)

A medium-level, host-simulated Embedded C project for a Trainee Embedded C Unit Testing Engineer role.

## Protocol
`AA 55 | LENGTH | MESSAGE_ID | PAYLOAD (0..32 bytes) | CRC8`

CRC: CRC-8/ATM, polynomial `0x07`, initial value `0x00`, non-reflected, xorout `0x00`. CRC covers LENGTH, MESSAGE_ID and PAYLOAD.

## Modules
- `uart_driver`: fixed-size RX ring buffer and overflow detection.
- `uart_protocol`: byte-stream state machine, length/header handling, CRC-8 and timeout.
- `uart_service`: connects the simulated receive ISR, RX queue and parser.
- `tests`: native C tests runnable with GCC.

## Build (MSYS2 UCRT64)
Open the UCRT64 terminal, change to this directory, then run:
```sh
gcc --version
make test
```
If `make` is unavailable:
```sh
gcc -std=c11 -Wall -Wextra -Werror -pedantic -Iinc src/*.c tests/test_main.c -o test_runner.exe
./test_runner.exe
```

## Coverage
```sh
make coverage
```
This generates gcov reports. Review branch counts as well as line counts; a high line-coverage percentage alone does not prove all decision outcomes were tested.

## Important engineering notes
- The ring buffer uses one empty slot to distinguish full from empty, so usable capacity is 63 bytes.
- `uart_service_receive_isr()` represents the byte-receive interrupt callback. In a real MCU, keep ISR work short.
- The timeout uses unsigned subtraction, which is safe across a 32-bit millisecond tick wrap for intervals shorter than half the counter range.
- This is a host-side simulation, not a production MCU HAL. Hardware register access and interrupt concurrency need target-specific integration.
- The parser currently resets on a malformed header/length/CRC; a production parser may add more sophisticated resynchronization and error-recovery policy.
- The tests use a small local CHECK harness so they run immediately with plain GCC. The next testing upgrade is to port the cases to Unity and add CMock hardware-driver mocks / Ceedling automation.
