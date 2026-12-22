#include "tests.h"
#include "tests_int64.h"
#include "tests_log.h"
#include <libfixmath/uint32.h>
#include <limits.h>

unsigned stack_depth;

static int test_width(void)
{
    ASSERT_EQ_INT(fix16_to_int(fix16_maximum), INT_MAX);
    ASSERT_EQ_INT(fix16_to_int(0x7FFF8000L), INT_MAX);
    ASSERT_EQ_INT(fix16_mul(fix16_maximum, 2 * fix16_one), fix16_overflow);
    ASSERT_EQ_INT(fix16_div(fix16_minimum, 2 * fix16_one), -0x40000000L);
#ifdef FIXMATH_NO_ROUNDING
    ASSERT_EQ_INT(fix16_sqrt(1048581L), 262144L);
    ASSERT_EQ_INT(fix16_mul(3, 32768L), 1);
    ASSERT_EQ_INT(fix16_div(-3, 2 * fix16_one), -1);
#else
    ASSERT_EQ_INT(fix16_sqrt(1048581L), 262145L);
    ASSERT_EQ_INT(fix16_mul(3, 32768L), 2);
    ASSERT_EQ_INT(fix16_div(-3, 2 * fix16_one), -2);
#endif
    ASSERT_EQ_INT(fix16_lerp16(0, 131072L, 65535), 131070L);
    ASSERT_EQ_INT(fix16_lerp16(fix16_one, 0, 0), fix16_one);

    ASSERT_EQ_INT(uint32_log2(0x80000000UL), 31);
    ASSERT_EQ_INT(F16C(-1, 5), -98304L);
    ASSERT_EQ_INT(fix16_log2(1), -16 * fix16_one);
    ASSERT_EQ_INT(fix16_log2(32768L), -fix16_one);
    ASSERT_EQ_INT(fix16_log2(1L << 30), 14 * fix16_one);
    ASSERT_EQ_INT(fix16_sqrt(1), 256);
    ASSERT_EQ_INT(fix16_sqrt(1048577L), 262144L);
    return 0;
}

// avr-run handles output and termination through simulated I/O ports.
static int output(char c, FILE *stream)
{
    (void)stream;
    *(volatile uint8_t *)0x52 = c;
    return 0;
}

int main(void)
{
    static FILE console = FDEV_SETUP_STREAM(output, NULL, _FDEV_SETUP_WRITE);
    stdout = stderr = &console;
    if (test_width() || test_log() || test_int64())
        *(volatile uint8_t *)0x49 = 0; // Abort
    else
        puts("PASS");
    *(volatile uint8_t *)0x4f = 0; // Exit
    return 0;
}
