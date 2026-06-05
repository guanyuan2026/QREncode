/*
 * Unit tests for QR_Encode module.
 * Tests the high-level QR encoding functions and utility helpers.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "QR_Encode.h"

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

/* --- Character classification tests --- */

static void test_IsNumeralData(void)
{
    printf("[test_IsNumeralData]\n");
    ASSERT("'0' is numeral", IsNumeralData('0') == TRUE);
    ASSERT("'5' is numeral", IsNumeralData('5') == TRUE);
    ASSERT("'9' is numeral", IsNumeralData('9') == TRUE);
    ASSERT("'A' is not numeral", IsNumeralData('A') == FALSE);
    ASSERT("' ' is not numeral", IsNumeralData(' ') == FALSE);
    ASSERT("'a' is not numeral", IsNumeralData('a') == FALSE);
    ASSERT("'/' is not numeral", IsNumeralData('/') == FALSE);
    ASSERT("':' is not numeral", IsNumeralData(':') == FALSE);
}

static void test_IsAlphabetData(void)
{
    printf("[test_IsAlphabetData]\n");
    /* QR alphanumeric set: 0-9, A-Z, space, $, %, *, +, -, ., /, : */
    ASSERT("'0' is alpha", IsAlphabetData('0') == TRUE);
    ASSERT("'9' is alpha", IsAlphabetData('9') == TRUE);
    ASSERT("'A' is alpha", IsAlphabetData('A') == TRUE);
    ASSERT("'Z' is alpha", IsAlphabetData('Z') == TRUE);
    ASSERT("' ' is alpha", IsAlphabetData(' ') == TRUE);
    ASSERT("'$' is alpha", IsAlphabetData('$') == TRUE);
    ASSERT("'%' is alpha", IsAlphabetData('%') == TRUE);
    ASSERT("'*' is alpha", IsAlphabetData('*') == TRUE);
    ASSERT("'+' is alpha", IsAlphabetData('+') == TRUE);
    ASSERT("'-' is alpha", IsAlphabetData('-') == TRUE);
    ASSERT("'.' is alpha", IsAlphabetData('.') == TRUE);
    ASSERT("'/' is alpha", IsAlphabetData('/') == TRUE);
    ASSERT("':' is alpha", IsAlphabetData(':') == TRUE);
    ASSERT("'a' is not alpha", IsAlphabetData('a') == FALSE);
    ASSERT("'!' is not alpha", IsAlphabetData('!') == FALSE);
}

static void test_AlphabetToBinaly(void)
{
    printf("[test_AlphabetToBinaly]\n");
    /* Per QR spec: '0'=0, ..., '9'=9, 'A'=10, ..., 'Z'=35,
     * ' '=36, '$'=37, '%'=38, '*'=39, '+'=40, '-'=41, '.'=42, '/'=43, ':'=44 */
    ASSERT("'0' -> 0", AlphabetToBinaly('0') == 0);
    ASSERT("'9' -> 9", AlphabetToBinaly('9') == 9);
    ASSERT("'A' -> 10", AlphabetToBinaly('A') == 10);
    ASSERT("'Z' -> 35", AlphabetToBinaly('Z') == 35);
    ASSERT("' ' -> 36", AlphabetToBinaly(' ') == 36);
    ASSERT("'$' -> 37", AlphabetToBinaly('$') == 37);
    ASSERT("'%' -> 38", AlphabetToBinaly('%') == 38);
    ASSERT("'*' -> 39", AlphabetToBinaly('*') == 39);
    ASSERT("'+' -> 40", AlphabetToBinaly('+') == 40);
    ASSERT("'-' -> 41", AlphabetToBinaly('-') == 41);
    ASSERT("'.' -> 42", AlphabetToBinaly('.') == 42);
    ASSERT("'/' -> 43", AlphabetToBinaly('/') == 43);
    ASSERT("':' -> 44", AlphabetToBinaly(':') == 44);
}

/* --- GetBitLength tests --- */

static void test_GetBitLength(void)
{
    printf("[test_GetBitLength]\n");

    /* Numeric mode for version group S (v1-9):
     * 4 (mode) + 10 (count) + 10*floor(n/3) + special for remainder */
    int bits;

    /* 1 digit in numeric mode, version group S */
    bits = GetBitLength(QR_MODE_NUMERAL, 1, QR_VRESION_S);
    ASSERT("numeric 1 digit vS > 0", bits > 0);

    /* 3 digits in numeric => should be 4+10+10 = 24 */
    bits = GetBitLength(QR_MODE_NUMERAL, 3, QR_VRESION_S);
    ASSERT("numeric 3 digits vS = 24", bits == 24);

    /* Alphanumeric 2 chars in version S => 4+9+11 = 24 */
    bits = GetBitLength(QR_MODE_ALPHABET, 2, QR_VRESION_S);
    ASSERT("alpha 2 chars vS = 24", bits == 24);

    /* 8-bit mode: 4 + 8 + 8*n (for version group S) */
    bits = GetBitLength(QR_MODE_8BIT, 1, QR_VRESION_S);
    ASSERT("8bit 1 byte vS = 20", bits == 20);

    bits = GetBitLength(QR_MODE_8BIT, 5, QR_VRESION_S);
    ASSERT("8bit 5 bytes vS = 52", bits == 52);
}

/* --- Encoding version selection --- */

static void test_GetEncodeVersion(void)
{
    printf("[test_GetEncodeVersion]\n");

    /* Short numeric string should fit version 1 */
    int v = GetEncodeVersion(0, "123", 3);
    ASSERT("'123' fits version 1", v >= 1);

    /* Longer string might need higher version */
    char longdata[200];
    memset(longdata, 'A', 199);
    longdata[199] = '\0';
    v = GetEncodeVersion(0, longdata, 199);
    ASSERT("199 alpha chars needs version > 1", v > 1);
}

/* --- Full encoding tests --- */

static void test_EncodeData_numeric(void)
{
    printf("[test_EncodeData_numeric]\n");

    bool result = EncodeData("12345");
    ASSERT("EncodeData '12345' succeeds", result == TRUE);
    ASSERT("symbol size > 0", m_nSymbleSize > 0);
    ASSERT("symbol size is 21 (version 1)", m_nSymbleSize == 21);

    /* Module data should contain some 1s (dark modules) */
    int has_dark = 0;
    int i, j;
    for (i = 0; i < m_nSymbleSize && !has_dark; i++) {
        for (j = 0; j < m_nSymbleSize; j++) {
            if (m_byModuleData[i][j] == 1) {
                has_dark = 1;
                break;
            }
        }
    }
    ASSERT("encoded data has dark modules", has_dark);
}

static void test_EncodeData_alpha(void)
{
    printf("[test_EncodeData_alpha]\n");

    bool result = EncodeData("HELLO");
    ASSERT("EncodeData 'HELLO' succeeds", result == TRUE);
    ASSERT("symbol size > 0", m_nSymbleSize > 0);
}

static void test_EncodeData_8bit(void)
{
    printf("[test_EncodeData_8bit]\n");

    bool result = EncodeData("hello world");
    ASSERT("EncodeData 'hello world' succeeds", result == TRUE);
    ASSERT("symbol size > 0", m_nSymbleSize > 0);
}

static void test_EncodeData_single_char(void)
{
    printf("[test_EncodeData_single_char]\n");

    bool result = EncodeData("A");
    ASSERT("EncodeData 'A' succeeds", result == TRUE);
    ASSERT("symbol size == 21 (version 1)", m_nSymbleSize == 21);
}

static void test_EncodeData_deterministic(void)
{
    printf("[test_EncodeData_deterministic]\n");

    EncodeData("TEST123");
    unsigned char saved[MAX_MODULESIZE][MAX_MODULESIZE];
    int size1 = m_nSymbleSize;
    int i, j;
    for (i = 0; i < m_nSymbleSize; i++) {
        for (j = 0; j < m_nSymbleSize; j++) {
            saved[i][j] = m_byModuleData[i][j];
        }
    }

    EncodeData("TEST123");
    ASSERT("same input produces same size", m_nSymbleSize == size1);

    int same = 1;
    for (i = 0; i < m_nSymbleSize && same; i++) {
        for (j = 0; j < m_nSymbleSize; j++) {
            if (m_byModuleData[i][j] != saved[i][j]) {
                same = 0;
                break;
            }
        }
    }
    ASSERT("same input produces identical module data", same);
}

static void test_EncodeData_different_inputs(void)
{
    printf("[test_EncodeData_different_inputs]\n");

    EncodeData("AAA");
    unsigned char saved[MAX_MODULESIZE][MAX_MODULESIZE];
    int i, j;
    for (i = 0; i < m_nSymbleSize; i++) {
        for (j = 0; j < m_nSymbleSize; j++) {
            saved[i][j] = m_byModuleData[i][j];
        }
    }

    EncodeData("BBB");

    int differ = 0;
    for (i = 0; i < m_nSymbleSize && !differ; i++) {
        for (j = 0; j < m_nSymbleSize; j++) {
            if (m_byModuleData[i][j] != saved[i][j]) {
                differ = 1;
                break;
            }
        }
    }
    ASSERT("different inputs produce different modules", differ);
}

static void test_EncodeData_finder_patterns(void)
{
    printf("[test_EncodeData_finder_patterns]\n");

    EncodeData("0");
    /* Finder patterns are 7x7 blocks at three corners of the QR code.
     * After masking, the outer ring should have alternating 1s.
     * The top-left corner at (0,0) should have a dark module. */
    ASSERT("top-left corner is dark", m_byModuleData[0][0] == 1);
    /* Last column of top-right finder */
    ASSERT("top-right corner is dark",
           m_byModuleData[0][m_nSymbleSize - 1] == 1);
    /* Bottom-left finder */
    ASSERT("bottom-left corner is dark",
           m_byModuleData[m_nSymbleSize - 1][0] == 1);
}

static void test_EncodeSourceData(void)
{
    printf("[test_EncodeSourceData]\n");

    /* EncodeSourceData returns the number of codewords or 0 on failure */
    int ret = EncodeSourceData("12345", 5, QR_VRESION_S);
    ASSERT("EncodeSourceData numeric returns > 0", ret > 0);

    ret = EncodeSourceData("HELLO", 5, QR_VRESION_S);
    ASSERT("EncodeSourceData alpha returns > 0", ret > 0);
}

static void test_SetBitStream(void)
{
    printf("[test_SetBitStream]\n");
    /* SetBitStream writes bits into internal codeword buffer.
     * We test that it returns the updated index. */
    int idx = SetBitStream(0, 0xFF, 8);
    ASSERT("SetBitStream writes 8 bits", idx == 8);

    idx = SetBitStream(8, 0x0A, 4);
    ASSERT("SetBitStream writes 4 more bits", idx == 12);
}

int main(void)
{
    printf("=== QR_Encode Unit Tests ===\n\n");

    test_IsNumeralData();
    test_IsAlphabetData();
    test_AlphabetToBinaly();
    test_GetBitLength();
    test_GetEncodeVersion();
    test_EncodeData_numeric();
    test_EncodeData_alpha();
    test_EncodeData_8bit();
    test_EncodeData_single_char();
    test_EncodeData_deterministic();
    test_EncodeData_different_inputs();
    test_EncodeData_finder_patterns();
    test_EncodeSourceData();
    test_SetBitStream();

    printf("\nResults: %d/%d passed\n", tests_passed, tests_run);
    return (tests_passed == tests_run) ? 0 : 1;
}
