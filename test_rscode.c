/*
 * Unit tests for Reed-Solomon codec module.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rscode.h"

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

static void test_init_rs_basic(void)
{
    printf("[test_init_rs_basic]\n");

    /* Standard QR code RS parameters: GF(2^8), polynomial 0x11d,
     * fcr=0, prim=1, nroots=10, pad=0 */
    RS *rs = init_rs(8, 0x11d, 0, 1, 10, 0);
    ASSERT("init_rs returns non-NULL", rs != NULL);
    free_rs_cache();
}

static void test_init_rs_invalid_params(void)
{
    printf("[test_init_rs_invalid_params]\n");

    /* symsize too large */
    RS *rs = init_rs(9, 0x11d, 0, 1, 10, 0);
    ASSERT("symsize 9 returns NULL", rs == NULL);

    /* symsize 0 */
    rs = init_rs(0, 0x11d, 0, 1, 10, 0);
    ASSERT("symsize 0 returns NULL", rs == NULL);

    /* negative symsize */
    rs = init_rs(-1, 0x11d, 0, 1, 10, 0);
    ASSERT("negative symsize returns NULL", rs == NULL);

    /* nroots >= 2^symsize */
    rs = init_rs(8, 0x11d, 0, 1, 255, 0);
    ASSERT("nroots=255 returns NULL for symsize=8", rs == NULL);

    /* negative nroots */
    rs = init_rs(8, 0x11d, 0, 1, -1, 0);
    ASSERT("negative nroots returns NULL", rs == NULL);

    /* prim = 0 */
    rs = init_rs(8, 0x11d, 0, 0, 10, 0);
    ASSERT("prim=0 returns NULL", rs == NULL);

    /* pad too large */
    rs = init_rs(8, 0x11d, 0, 1, 10, 245);
    ASSERT("pad=245 returns NULL (too large)", rs == NULL);
}

static void test_encode_rs_basic(void)
{
    printf("[test_encode_rs_basic]\n");

    /* GF(2^8), polynomial 0x11d, fcr=0, prim=1, nroots=10, pad=0 */
    RS *rs = init_rs(8, 0x11d, 0, 1, 10, 0);
    ASSERT("init_rs succeeds", rs != NULL);
    if (rs == NULL) return;

    unsigned char data[245]; /* nn - nroots = 255 - 10 = 245 */
    unsigned char parity[10];

    memset(data, 0, sizeof(data));
    memset(parity, 0, sizeof(parity));

    /* all-zero data should produce all-zero parity */
    encode_rs_char(rs, data, parity);

    int all_zero = 1;
    int i;
    for (i = 0; i < 10; i++) {
        if (parity[i] != 0) all_zero = 0;
    }
    ASSERT("all-zero data produces all-zero parity", all_zero);

    /* non-zero data should produce non-zero parity */
    data[0] = 1;
    memset(parity, 0, sizeof(parity));
    encode_rs_char(rs, data, parity);

    int has_nonzero = 0;
    for (i = 0; i < 10; i++) {
        if (parity[i] != 0) has_nonzero = 1;
    }
    ASSERT("non-zero data produces non-zero parity", has_nonzero);

    free_rs_cache();
}

static void test_encode_rs_deterministic(void)
{
    printf("[test_encode_rs_deterministic]\n");

    RS *rs = init_rs(8, 0x11d, 0, 1, 10, 0);
    ASSERT("init_rs succeeds", rs != NULL);
    if (rs == NULL) return;

    unsigned char data[245];
    unsigned char parity1[10], parity2[10];
    int i;

    /* fill with test pattern */
    for (i = 0; i < 245; i++) {
        data[i] = (unsigned char)(i & 0xFF);
    }

    encode_rs_char(rs, data, parity1);
    encode_rs_char(rs, data, parity2);

    ASSERT("same input produces same parity",
           memcmp(parity1, parity2, 10) == 0);

    free_rs_cache();
}

static void test_encode_rs_different_data(void)
{
    printf("[test_encode_rs_different_data]\n");

    RS *rs = init_rs(8, 0x11d, 0, 1, 10, 0);
    ASSERT("init_rs succeeds", rs != NULL);
    if (rs == NULL) return;

    unsigned char data1[245], data2[245];
    unsigned char parity1[10], parity2[10];

    memset(data1, 0, sizeof(data1));
    memset(data2, 0, sizeof(data2));
    data1[0] = 0x01;
    data2[0] = 0x02;

    encode_rs_char(rs, data1, parity1);
    encode_rs_char(rs, data2, parity2);

    ASSERT("different data produces different parity",
           memcmp(parity1, parity2, 10) != 0);

    free_rs_cache();
}

static void test_init_rs_caching(void)
{
    printf("[test_init_rs_caching]\n");

    /* Calling init_rs with same params should return cached instance */
    RS *rs1 = init_rs(8, 0x11d, 0, 1, 10, 0);
    RS *rs2 = init_rs(8, 0x11d, 0, 1, 10, 0);
    ASSERT("cached RS returns same pointer", rs1 == rs2);

    /* Different params should return different instance */
    RS *rs3 = init_rs(8, 0x11d, 0, 1, 7, 0);
    ASSERT("different nroots returns different pointer", rs1 != rs3);

    free_rs_cache();
}

static void test_encode_rs_with_padding(void)
{
    printf("[test_encode_rs_with_padding]\n");

    /* pad=200 means data length is 255 - 10 - 200 = 45 */
    RS *rs = init_rs(8, 0x11d, 0, 1, 10, 200);
    ASSERT("init_rs with pad=200 succeeds", rs != NULL);
    if (rs == NULL) return;

    unsigned char data[45];
    unsigned char parity[10];
    int i;

    for (i = 0; i < 45; i++) {
        data[i] = (unsigned char)(i + 1);
    }
    memset(parity, 0, sizeof(parity));

    encode_rs_char(rs, data, parity);

    int has_nonzero = 0;
    for (i = 0; i < 10; i++) {
        if (parity[i] != 0) has_nonzero = 1;
    }
    ASSERT("padded RS produces non-zero parity for non-zero data", has_nonzero);

    free_rs_cache();
}

static void test_free_rs_cache(void)
{
    printf("[test_free_rs_cache]\n");

    init_rs(8, 0x11d, 0, 1, 10, 0);
    init_rs(8, 0x11d, 0, 1, 7, 0);
    /* should not crash */
    free_rs_cache();

    /* re-init after cache clear should work */
    RS *rs = init_rs(8, 0x11d, 0, 1, 10, 0);
    ASSERT("init_rs after cache clear succeeds", rs != NULL);

    free_rs_cache();
}

int main(void)
{
    printf("=== Reed-Solomon Unit Tests ===\n\n");

    test_init_rs_basic();
    test_init_rs_invalid_params();
    test_encode_rs_basic();
    test_encode_rs_deterministic();
    test_encode_rs_different_data();
    test_init_rs_caching();
    test_encode_rs_with_padding();
    test_free_rs_cache();

    printf("\nResults: %d/%d passed\n", tests_passed, tests_run);
    return (tests_passed == tests_run) ? 0 : 1;
}
