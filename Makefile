CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Werror -pedantic -Iinc
SRC = src/uart_protocol.c src/uart_driver.c src/uart_service.c
TEST = tests/test_main.c

.PHONY: all test coverage clean
all: test_runner

test_runner: $(SRC) $(TEST)
	$(CC) $(CFLAGS) $(SRC) $(TEST) -o test_runner

test: test_runner
	./test_runner

coverage:
	$(CC) $(CFLAGS) --coverage $(SRC) $(TEST) -o test_runner
	./test_runner
	gcov -b $(SRC)

clean:
	rm -f test_runner *.gcda *.gcno *.gcov src/*.gcda src/*.gcno
