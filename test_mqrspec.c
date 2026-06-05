/*
 * Unit tests for mqrspec (Micro QR Code specification) module.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "qrencode.h"
#include "mqrspec.h"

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

static void test_getWidth(void)
{
    printf("[test_getWidth]\n");
    /* MQR version 1 => 11, version 2 => 13, version 3 => 15, version 4 => 17 */
    ASSERT("MQR v1 width=11", MQRspec_getWidth(1) == 11);
    ASSERT("MQR v2 width=13", MQRspec_getWidth(2) == 13);
    ASSERT("MQR v3 width=15", MQRspec_getWidth(3) == 15);
    ASSERT("MQR v4 width=17", MQRspec_getWidth(4) == 17);
}

static void test_getDataLength(void)
{
    printf("[test_getDataLength]\n");
    /* Version 1 only supports error detection (L), data = 3 bytes */
    int d = MQRspec_getDataLength(1, QR_ECLEVEL_L);
    ASSERT("MQR v1 L data > 0", d > 0);

    /* Version 4 Level L should have more data than version 1 */
    int d4 = MQRspec_getDataLength(4, QR_ECLEVEL_L);
    ASSERT("MQR v4 L data > v1 L data", d4 > d);
}

static void test_getDataLengthBit(void)
{
    printf("[test_getDataLengthBit]\n");
    int bits = MQRspec_getDataLengthBit(1, QR_ECLEVEL_L);
    ASSERT("MQR v1 L bits > 0", bits > 0);

    int bits4 = MQRspec_getDataLengthBit(4, QR_ECLEVEL_L);
    ASSERT("MQR v4 L bits > v1 L bits", bits4 > bits);
}

static void test_getECCLength(void)
{
    printf("[test_getECCLength]\n");
    int ecc = MQRspec_getECCLength(1, QR_ECLEVEL_L);
    ASSERT("MQR v1 L ecc >= 0", ecc >= 0);

    /* Higher error correction level should have more ECC */
    int eccL = MQRspec_getECCLength(4, QR_ECLEVEL_L);
    int eccQ = MQRspec_getECCLength(4, QR_ECLEVEL_Q);
    ASSERT("MQR v4 Q ecc >= v4 L ecc", eccQ >= eccL);
}

static void test_data_ecc_consistency(void)
{
    printf("[test_data_ecc_consistency]\n");
    /* Data + ECC should be consistent across versions/levels */
    int d4l = MQRspec_getDataLength(4, QR_ECLEVEL_L);
    int e4l = MQRspec_getECCLength(4, QR_ECLEVEL_L);
    ASSERT("v4 L data+ecc > 0", d4l + e4l > 0);

    /* Higher ECC level => less data capacity */
    int d4q = MQRspec_getDataLength(4, QR_ECLEVEL_Q);
    ASSERT("v4 Q data <= v4 L data", d4q <= d4l);
}

static void test_width_formula(void)
{
    printf("[test_width_formula]\n");
    /* MQR width = 2*version + 9 */
    ASSERT("v1: 2*1+9=11", MQRspec_getWidth(1) == 2*1+9);
    ASSERT("v2: 2*2+9=13", MQRspec_getWidth(2) == 2*2+9);
    ASSERT("v3: 2*3+9=15", MQRspec_getWidth(3) == 2*3+9);
    ASSERT("v4: 2*4+9=17", MQRspec_getWidth(4) == 2*4+9);
}

static void test_lengthIndicator(void)
{
    printf("[test_lengthIndicator]\n");
    /* Numeric mode length indicator for MQR versions */
    int li1 = MQRspec_lengthIndicator(QR_MODE_NUM, 1);
    ASSERT("MQR numeric v1 length indicator > 0", li1 > 0);

    int li4 = MQRspec_lengthIndicator(QR_MODE_NUM, 4);
    ASSERT("MQR numeric v4 length indicator >= v1", li4 >= li1);
}

static void test_maximumWords(void)
{
    printf("[test_maximumWords]\n");
    int mw = MQRspec_maximumWords(QR_MODE_NUM, 4);
    ASSERT("MQR numeric v4 max words > 0", mw > 0);

    /* 8-bit mode should also work */
    int mw8 = MQRspec_maximumWords(QR_MODE_8, 4);
    ASSERT("MQR 8bit v4 max words > 0", mw8 > 0);
}

static void test_getFormatInfo(void)
{
    printf("[test_getFormatInfo]\n");
    unsigned int fi = MQRspec_getFormatInfo(0, 1, QR_ECLEVEL_L);
    ASSERT("MQR format info is non-zero", fi != 0);

    /* Different masks should give different format info */
    unsigned int fi2 = MQRspec_getFormatInfo(1, 1, QR_ECLEVEL_L);
    ASSERT("different mask => different format info", fi != fi2);
}

static void test_newFrame(void)
{
    printf("[test_newFrame]\n");
    unsigned char *frame = MQRspec_newFrame(1);
    ASSERT("MQR newFrame v1 returns non-NULL", frame != NULL);
    if (frame != NULL) {
        /* Check finder pattern marker at (0,0) */
        ASSERT("MQR frame[0] has finder marker", (frame[0] & 0x80) != 0);
        free(frame);
    }

    frame = MQRspec_newFrame(4);
    ASSERT("MQR newFrame v4 returns non-NULL", frame != NULL);
    if (frame != NULL) {
        free(frame);
    }

    MQRspec_clearCache();
}

static void test_frame_cache(void)
{
    printf("[test_frame_cache]\n");
    unsigned char *f1 = MQRspec_newFrame(2);
    unsigned char *f2 = MQRspec_newFrame(2);
    ASSERT("MQR cached frames are different pointers", f1 != f2);
    int width = MQRspec_getWidth(2);
    ASSERT("MQR cached frames have same content",
           memcmp(f1, f2, width * width) == 0);
    free(f1);
    free(f2);
    MQRspec_clearCache();
}

int main(void)
{
    printf("=== MQRspec Unit Tests ===\n\n");

    test_getWidth();
    test_getDataLength();
    test_getDataLengthBit();
    test_getECCLength();
    test_data_ecc_consistency();
    test_width_formula();
    test_lengthIndicator();
    test_maximumWords();
    test_getFormatInfo();
    test_newFrame();
    test_frame_cache();

    printf("\nResults: %d/%d passed\n", tests_passed, tests_run);
    return (tests_passed == tests_run) ? 0 : 1;
}
