/*
 * Unit tests for bitstream module.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "bitstream.h"

static int tests_run = 0;
static int tests_passed = 0;

#define ASSERT(msg, cond) do { \
    tests_run++; \
    if (!(cond)) { \
        printf("  FAIL: %s\n", msg); \
    } else { \
        tests_passed++; \
    } \
} while(0)

static void test_new_and_free(void)
{
    printf("[test_new_and_free]\n");
    BitStream *bs = BitStream_new();
    ASSERT("BitStream_new returns non-NULL", bs != NULL);
    ASSERT("new bitstream has length 0", BitStream_size(bs) == 0);
    BitStream_free(bs);

    /* freeing NULL should not crash */
    BitStream_free(NULL);
}

static void test_appendNum(void)
{
    printf("[test_appendNum]\n");
    BitStream *bs = BitStream_new();
    int ret;

    /* append 0 bits => no-op */
    ret = BitStream_appendNum(bs, 0, 42);
    ASSERT("appendNum 0 bits returns 0", ret == 0);
    ASSERT("size still 0 after appending 0 bits", BitStream_size(bs) == 0);

    /* append 8 bits of value 0xA5 = 10100101 */
    ret = BitStream_appendNum(bs, 8, 0xA5);
    ASSERT("appendNum 8 bits returns 0", ret == 0);
    ASSERT("size is 8 after appendNum(8,0xA5)", BitStream_size(bs) == 8);

    /* verify bit pattern: 1,0,1,0,0,1,0,1 */
    ASSERT("bit 0 is 1", bs->data[0] == 1);
    ASSERT("bit 1 is 0", bs->data[1] == 0);
    ASSERT("bit 2 is 1", bs->data[2] == 1);
    ASSERT("bit 3 is 0", bs->data[3] == 0);
    ASSERT("bit 4 is 0", bs->data[4] == 0);
    ASSERT("bit 5 is 1", bs->data[5] == 1);
    ASSERT("bit 6 is 0", bs->data[6] == 0);
    ASSERT("bit 7 is 1", bs->data[7] == 1);

    /* append another 4 bits of value 0x0F = 1111 */
    ret = BitStream_appendNum(bs, 4, 0x0F);
    ASSERT("appendNum 4 bits returns 0", ret == 0);
    ASSERT("size is 12 after appending 4 more bits", BitStream_size(bs) == 12);
    ASSERT("bit 8 is 1", bs->data[8] == 1);
    ASSERT("bit 9 is 1", bs->data[9] == 1);
    ASSERT("bit 10 is 1", bs->data[10] == 1);
    ASSERT("bit 11 is 1", bs->data[11] == 1);

    BitStream_free(bs);
}

static void test_appendBytes(void)
{
    printf("[test_appendBytes]\n");
    BitStream *bs = BitStream_new();
    unsigned char data[] = {0xFF, 0x00};
    int ret;

    /* append 0 bytes => no-op */
    ret = BitStream_appendBytes(bs, 0, data);
    ASSERT("appendBytes 0 returns 0", ret == 0);
    ASSERT("size still 0", BitStream_size(bs) == 0);

    /* append 2 bytes */
    ret = BitStream_appendBytes(bs, 2, data);
    ASSERT("appendBytes 2 returns 0", ret == 0);
    ASSERT("size is 16", BitStream_size(bs) == 16);

    /* first byte 0xFF => all 1s */
    int i;
    int all_ones = 1;
    for (i = 0; i < 8; i++) {
        if (bs->data[i] != 1) all_ones = 0;
    }
    ASSERT("first 8 bits are all 1", all_ones);

    /* second byte 0x00 => all 0s */
    int all_zeros = 1;
    for (i = 8; i < 16; i++) {
        if (bs->data[i] != 0) all_zeros = 0;
    }
    ASSERT("next 8 bits are all 0", all_zeros);

    BitStream_free(bs);
}

static void test_append(void)
{
    printf("[test_append]\n");
    BitStream *bs1 = BitStream_new();
    BitStream *bs2 = BitStream_new();
    int ret;

    /* append NULL => error */
    ret = BitStream_append(bs1, NULL);
    ASSERT("append NULL returns -1", ret == -1);

    /* append empty to empty => ok, still empty */
    ret = BitStream_append(bs1, bs2);
    ASSERT("append empty returns 0", ret == 0);
    ASSERT("size still 0", BitStream_size(bs1) == 0);

    /* populate bs2 and append to empty bs1 */
    BitStream_appendNum(bs2, 4, 0x0A); /* 1010 */
    ret = BitStream_append(bs1, bs2);
    ASSERT("append to empty returns 0", ret == 0);
    ASSERT("bs1 size is 4", BitStream_size(bs1) == 4);

    /* append bs2 again to non-empty bs1 */
    ret = BitStream_append(bs1, bs2);
    ASSERT("append to non-empty returns 0", ret == 0);
    ASSERT("bs1 size is 8", BitStream_size(bs1) == 8);

    BitStream_free(bs1);
    BitStream_free(bs2);
}

static void test_toByte(void)
{
    printf("[test_toByte]\n");
    BitStream *bs = BitStream_new();
    unsigned char *bytes;

    /* empty stream */
    bytes = BitStream_toByte(bs);
    ASSERT("toByte on empty returns NULL", bytes == NULL);

    /* 8 bits: 0xA5 = 10100101 */
    BitStream_appendNum(bs, 8, 0xA5);
    bytes = BitStream_toByte(bs);
    ASSERT("toByte returns non-NULL", bytes != NULL);
    ASSERT("byte value is 0xA5", bytes[0] == 0xA5);
    free(bytes);

    /* add 4 more bits: 0x0F = 1111 => total 12 bits */
    BitStream_appendNum(bs, 4, 0x0F);
    bytes = BitStream_toByte(bs);
    ASSERT("toByte returns non-NULL for 12 bits", bytes != NULL);
    ASSERT("first byte is 0xA5", bytes[0] == 0xA5);
    /* second byte: 4 bits packed without left-padding => 0x0F */
    ASSERT("second byte is 0x0F (partial)", bytes[1] == 0x0F);
    free(bytes);

    /* 16 bits: 0xA5 + 0xFF */
    BitStream_free(bs);
    bs = BitStream_new();
    BitStream_appendNum(bs, 8, 0xA5);
    BitStream_appendNum(bs, 8, 0xFF);
    bytes = BitStream_toByte(bs);
    ASSERT("byte[0] is 0xA5", bytes[0] == 0xA5);
    ASSERT("byte[1] is 0xFF", bytes[1] == 0xFF);
    free(bytes);

    BitStream_free(bs);
}

static void test_appendNum_single_bit(void)
{
    printf("[test_appendNum_single_bit]\n");
    BitStream *bs = BitStream_new();

    BitStream_appendNum(bs, 1, 1);
    ASSERT("size is 1", BitStream_size(bs) == 1);
    ASSERT("bit is 1", bs->data[0] == 1);

    BitStream_appendNum(bs, 1, 0);
    ASSERT("size is 2", BitStream_size(bs) == 2);
    ASSERT("bit 1 is 0", bs->data[1] == 0);

    BitStream_free(bs);
}

static void test_appendNum_large(void)
{
    printf("[test_appendNum_large]\n");
    BitStream *bs = BitStream_new();

    /* 16-bit value */
    BitStream_appendNum(bs, 16, 0xBEEF);
    ASSERT("size is 16", BitStream_size(bs) == 16);

    unsigned char *bytes = BitStream_toByte(bs);
    ASSERT("high byte is 0xBE", bytes[0] == 0xBE);
    ASSERT("low byte is 0xEF", bytes[1] == 0xEF);
    free(bytes);

    BitStream_free(bs);
}

int main(void)
{
    printf("=== BitStream Unit Tests ===\n\n");

    test_new_and_free();
    test_appendNum();
    test_appendBytes();
    test_append();
    test_toByte();
    test_appendNum_single_bit();
    test_appendNum_large();

    printf("\nResults: %d/%d passed\n", tests_passed, tests_run);
    return (tests_passed == tests_run) ? 0 : 1;
}
