/*
 * Unit tests for qrspec module.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "qrencode.h"
#include "qrspec.h"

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
    /* Version 1 => 21, Version 2 => 25, ..., Version N => 17 + 4*N */
    ASSERT("version 1 width is 21", QRspec_getWidth(1) == 21);
    ASSERT("version 2 width is 25", QRspec_getWidth(2) == 25);
    ASSERT("version 10 width is 57", QRspec_getWidth(10) == 57);
    ASSERT("version 40 width is 177", QRspec_getWidth(40) == 177);
}

static void test_getDataLength(void)
{
    printf("[test_getDataLength]\n");
    /* Version 1, Level L: total words=26, ecc=7, data=19 */
    ASSERT("v1 L data=19", QRspec_getDataLength(1, QR_ECLEVEL_L) == 19);
    /* Version 1, Level H: total words=26, ecc=17, data=9 */
    ASSERT("v1 H data=9", QRspec_getDataLength(1, QR_ECLEVEL_H) == 9);
    /* Version 2, Level L: total=44, ecc=10, data=34 */
    ASSERT("v2 L data=34", QRspec_getDataLength(2, QR_ECLEVEL_L) == 34);
    /* Version 40, Level L: total=3706, ecc=750, data=2956 */
    ASSERT("v40 L data=2956", QRspec_getDataLength(40, QR_ECLEVEL_L) == 2956);
}

static void test_getECCLength(void)
{
    printf("[test_getECCLength]\n");
    ASSERT("v1 L ecc=7", QRspec_getECCLength(1, QR_ECLEVEL_L) == 7);
    ASSERT("v1 H ecc=17", QRspec_getECCLength(1, QR_ECLEVEL_H) == 17);
    ASSERT("v2 M ecc=16", QRspec_getECCLength(2, QR_ECLEVEL_M) == 16);
    ASSERT("v40 L ecc=750", QRspec_getECCLength(40, QR_ECLEVEL_L) == 750);
}

static void test_data_plus_ecc_equals_total(void)
{
    printf("[test_data_plus_ecc_equals_total]\n");
    /* For version 1: total code words = 26 */
    int data = QRspec_getDataLength(1, QR_ECLEVEL_L);
    int ecc = QRspec_getECCLength(1, QR_ECLEVEL_L);
    ASSERT("v1 L data+ecc=26", data + ecc == 26);

    data = QRspec_getDataLength(1, QR_ECLEVEL_H);
    ecc = QRspec_getECCLength(1, QR_ECLEVEL_H);
    ASSERT("v1 H data+ecc=26", data + ecc == 26);

    data = QRspec_getDataLength(5, QR_ECLEVEL_Q);
    ecc = QRspec_getECCLength(5, QR_ECLEVEL_Q);
    ASSERT("v5 Q data+ecc=134", data + ecc == 134);
}

static void test_getMinimumVersion(void)
{
    printf("[test_getMinimumVersion]\n");
    /* 19 bytes fits in version 1 at level L */
    ASSERT("19 bytes -> v1 at L", QRspec_getMinimumVersion(19, QR_ECLEVEL_L) == 1);
    /* 20 bytes needs version 2 at level L */
    ASSERT("20 bytes -> v2 at L", QRspec_getMinimumVersion(20, QR_ECLEVEL_L) == 2);
    /* 1 byte fits in version 1 */
    ASSERT("1 byte -> v1 at L", QRspec_getMinimumVersion(1, QR_ECLEVEL_L) == 1);
    /* Very large data that exceeds all versions */
    ASSERT("huge data -> -1", QRspec_getMinimumVersion(3000, QR_ECLEVEL_L) == -1);
    /* H level has less data capacity */
    ASSERT("19 bytes -> v2 at H", QRspec_getMinimumVersion(19, QR_ECLEVEL_H) > 1);
}

static void test_getRemainder(void)
{
    printf("[test_getRemainder]\n");
    ASSERT("v1 remainder is 0", QRspec_getRemainder(1) == 0);
    ASSERT("v2 remainder is 7", QRspec_getRemainder(2) == 7);
    ASSERT("v7 remainder is 0", QRspec_getRemainder(7) == 0);
    ASSERT("v14 remainder is 3", QRspec_getRemainder(14) == 3);
    ASSERT("v21 remainder is 4", QRspec_getRemainder(21) == 4);
    ASSERT("v40 remainder is 0", QRspec_getRemainder(40) == 0);
}

static void test_lengthIndicator(void)
{
    printf("[test_lengthIndicator]\n");
    /* Numeric mode: v1-9 => 10, v10-26 => 12, v27-40 => 14 */
    ASSERT("numeric v1 => 10", QRspec_lengthIndicator(QR_MODE_NUM, 1) == 10);
    ASSERT("numeric v9 => 10", QRspec_lengthIndicator(QR_MODE_NUM, 9) == 10);
    ASSERT("numeric v10 => 12", QRspec_lengthIndicator(QR_MODE_NUM, 10) == 12);
    ASSERT("numeric v26 => 12", QRspec_lengthIndicator(QR_MODE_NUM, 26) == 12);
    ASSERT("numeric v27 => 14", QRspec_lengthIndicator(QR_MODE_NUM, 27) == 14);
    ASSERT("numeric v40 => 14", QRspec_lengthIndicator(QR_MODE_NUM, 40) == 14);

    /* Alphanumeric: v1-9 => 9, v10-26 => 11, v27-40 => 13 */
    ASSERT("AN v1 => 9", QRspec_lengthIndicator(QR_MODE_AN, 1) == 9);
    ASSERT("AN v10 => 11", QRspec_lengthIndicator(QR_MODE_AN, 10) == 11);
    ASSERT("AN v27 => 13", QRspec_lengthIndicator(QR_MODE_AN, 27) == 13);

    /* 8-bit: v1-9 => 8, v10-26 => 16, v27-40 => 16 */
    ASSERT("8bit v1 => 8", QRspec_lengthIndicator(QR_MODE_8, 1) == 8);
    ASSERT("8bit v10 => 16", QRspec_lengthIndicator(QR_MODE_8, 10) == 16);
    ASSERT("8bit v27 => 16", QRspec_lengthIndicator(QR_MODE_8, 27) == 16);

    /* Kanji: v1-9 => 8, v10-26 => 10, v27-40 => 12 */
    ASSERT("kanji v1 => 8", QRspec_lengthIndicator(QR_MODE_KANJI, 1) == 8);
    ASSERT("kanji v10 => 10", QRspec_lengthIndicator(QR_MODE_KANJI, 10) == 10);
    ASSERT("kanji v27 => 12", QRspec_lengthIndicator(QR_MODE_KANJI, 27) == 12);
}

static void test_maximumWords(void)
{
    printf("[test_maximumWords]\n");
    /* Numeric v1: 10-bit length indicator => max 1023 */
    int max_num = QRspec_maximumWords(QR_MODE_NUM, 1);
    ASSERT("numeric v1 max is 1023", max_num == 1023);

    /* AN v1: 9-bit indicator => max 511 */
    int max_an = QRspec_maximumWords(QR_MODE_AN, 1);
    ASSERT("AN v1 max is 511", max_an == 511);

    /* 8-bit v1: 8-bit indicator => max 255 */
    int max_8 = QRspec_maximumWords(QR_MODE_8, 1);
    ASSERT("8bit v1 max is 255", max_8 == 255);

    /* Kanji v1: 8-bit indicator => max 255 * 2 = 510 bytes */
    int max_kanji = QRspec_maximumWords(QR_MODE_KANJI, 1);
    ASSERT("kanji v1 max is 510", max_kanji == 510);
}

static void test_getVersionPattern(void)
{
    printf("[test_getVersionPattern]\n");
    /* Version < 7 => 0 */
    ASSERT("v1 version pattern is 0", QRspec_getVersionPattern(1) == 0);
    ASSERT("v6 version pattern is 0", QRspec_getVersionPattern(6) == 0);
    /* Version 7 should return a non-zero pattern */
    ASSERT("v7 version pattern is non-zero", QRspec_getVersionPattern(7) != 0);
    /* Version 7 pattern from spec: 0x07C94 */
    ASSERT("v7 version pattern is 0x07C94", QRspec_getVersionPattern(7) == 0x07C94);
}

static void test_getFormatInfo(void)
{
    printf("[test_getFormatInfo]\n");
    /* Format info is a 15-bit BCH code */
    unsigned int fi = QRspec_getFormatInfo(0, QR_ECLEVEL_L);
    ASSERT("format info mask=0 level=L is non-zero", fi != 0);

    /* Different masks should produce different format info */
    unsigned int fi2 = QRspec_getFormatInfo(1, QR_ECLEVEL_L);
    ASSERT("different mask => different format info", fi != fi2);

    /* Different levels should produce different format info */
    unsigned int fi3 = QRspec_getFormatInfo(0, QR_ECLEVEL_H);
    ASSERT("different level => different format info", fi != fi3);
}

static void test_getEccSpec(void)
{
    printf("[test_getEccSpec]\n");
    int spec[5];

    /* Version 1, Level L: 1 block, data=19, ecc=7 */
    QRspec_getEccSpec(1, QR_ECLEVEL_L, spec);
    ASSERT("v1 L block1 count = 1", spec[0] == 1);
    ASSERT("v1 L block1 data = 19", spec[1] == 19);
    ASSERT("v1 L block1 ecc = 7", spec[2] == 7);
    ASSERT("v1 L block2 count = 0", spec[3] == 0);

    /* Version 5, Level Q: 2 blocks type1 + 2 blocks type2 */
    QRspec_getEccSpec(5, QR_ECLEVEL_Q, spec);
    ASSERT("v5 Q total RS blocks > 1", QRspec_rsBlockNum(spec) > 1);
    /* data + ecc should reconstruct total */
    int totalData = QRspec_rsDataLength(spec);
    int totalEcc = QRspec_rsEccLength(spec);
    ASSERT("v5 Q data+ecc=134", totalData + totalEcc == 134);
}

static void test_newFrame(void)
{
    printf("[test_newFrame]\n");
    /* Version 1: 21x21 */
    unsigned char *frame = QRspec_newFrame(1);
    ASSERT("newFrame v1 returns non-NULL", frame != NULL);
    if (frame != NULL) {
        /* Check that finder patterns are placed (top-left corner) */
        /* Top-left finder pattern starts with 0xc1 markers */
        ASSERT("frame[0][0] has finder marker", (frame[0] & 0x80) != 0);
        free(frame);
    }

    /* Version 2 */
    frame = QRspec_newFrame(2);
    ASSERT("newFrame v2 returns non-NULL", frame != NULL);
    if (frame != NULL) {
        free(frame);
    }

    QRspec_clearCache();
}

static void test_frame_cache(void)
{
    printf("[test_frame_cache]\n");
    unsigned char *f1 = QRspec_newFrame(1);
    unsigned char *f2 = QRspec_newFrame(1);
    /* Each call should return a new copy (different pointer) */
    ASSERT("cached frames are different pointers", f1 != f2);
    /* But content should be the same */
    int width = QRspec_getWidth(1);
    ASSERT("cached frames have same content",
           memcmp(f1, f2, width * width) == 0);
    free(f1);
    free(f2);
    QRspec_clearCache();
}

int main(void)
{
    printf("=== QRspec Unit Tests ===\n\n");

    test_getWidth();
    test_getDataLength();
    test_getECCLength();
    test_data_plus_ecc_equals_total();
    test_getMinimumVersion();
    test_getRemainder();
    test_lengthIndicator();
    test_maximumWords();
    test_getVersionPattern();
    test_getFormatInfo();
    test_getEccSpec();
    test_newFrame();
    test_frame_cache();

    printf("\nResults: %d/%d passed\n", tests_passed, tests_run);
    return (tests_passed == tests_run) ? 0 : 1;
}
