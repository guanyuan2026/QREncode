CC = gcc
CFLAGS = -Wall -Wextra -g

SRCS = bitstream.c rscode.c qrspec.c mqrspec.c qrinput.c qrencode.c mask.c mmask.c split.c QR_Encode.c
OBJS = $(SRCS:.c=.o)

TEST_SRCS = test_bitstream.c test_rscode.c test_qrspec.c test_mqrspec.c test_qr_encode.c
TEST_BINS = $(TEST_SRCS:.c=)

.PHONY: all test clean

all: test

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

test_bitstream: test_bitstream.c bitstream.o
	$(CC) $(CFLAGS) -o $@ $^

test_rscode: test_rscode.c rscode.o
	$(CC) $(CFLAGS) -o $@ $^

test_qrspec: test_qrspec.c qrspec.o qrinput.o qrencode.o bitstream.o rscode.o split.o mask.o mmask.o mqrspec.o
	$(CC) $(CFLAGS) -o $@ $^ -lm

test_mqrspec: test_mqrspec.c mqrspec.o qrinput.o qrencode.o bitstream.o rscode.o split.o mask.o mmask.o qrspec.o
	$(CC) $(CFLAGS) -o $@ $^ -lm

test_qr_encode: test_qr_encode.c QR_Encode.o
	$(CC) $(CFLAGS) -o $@ $^

test: $(TEST_BINS)
	@passed=0; failed=0; total=0; \
	for t in $(TEST_BINS); do \
		total=$$((total + 1)); \
		echo "=== Running $$t ==="; \
		if ./$$t; then \
			passed=$$((passed + 1)); \
		else \
			failed=$$((failed + 1)); \
		fi; \
		echo ""; \
	done; \
	echo "=== Summary: $$passed/$$total passed, $$failed failed ===";\
	[ $$failed -eq 0 ]

clean:
	rm -f $(OBJS) $(TEST_BINS)
