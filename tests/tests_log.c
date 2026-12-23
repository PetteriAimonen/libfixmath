#include "tests_log.h"
#include "tests.h"

int test_log(void)
{
    ASSERT_EQ_INT(fix16_log(0), fix16_minimum);
    ASSERT_EQ_INT(fix16_log(-fix16_one), fix16_minimum);

    /* Exercise scaling below 1 and above 100, as well as the unscaled range. */
    const fix16_t inputs[] = {
        fix16_one / 4, fix16_one, fix16_from_int(2), fix16_from_int(256)
    };
    for (size_t i = 0; i < sizeof(inputs) / sizeof(inputs[0]); ++i)
    {
        double x = fix16_to_dbl(inputs[i]);
        ASSERT_NEAR_DOUBLE(log(x), fix16_to_dbl(fix16_log(inputs[i])),
                           fix16_to_dbl(8), "log(%f)", x);
    }
    // Powers of two and nearby mantissas exercise exact small-input normalization.
    for (int shift = 0; shift < 16; ++shift)
    {
        const fix16_t power = fix16_one >> shift;
        const fix16_t small[] = {power, power - 1, power / 2 + power / 4};
        for (size_t i = 0; i < sizeof(small) / sizeof(small[0]); ++i)
        {
            double x = fix16_to_dbl(small[i]);
            ASSERT_NEAR_DOUBLE(log(x), fix16_to_dbl(fix16_log(small[i])),
                               fix16_to_dbl(8), "log(%f)", x);
        }
    }
    ASSERT_NEAR_DOUBLE(log(fix16_to_dbl(1)), fix16_to_dbl(fix16_log(1)),
                       fix16_to_dbl(8), "log of smallest positive input");

    /* Exact small-input normalization checks (also guards 16-bit int CLZ). */
#ifdef FIXMATH_NO_ROUNDING
    ASSERT_EQ_INT(fix16_log(32768L), -45425L);
#else
    ASSERT_EQ_INT(fix16_log(32768L), -45426L);
#endif

    ASSERT_EQ_INT(fix16_log2(0), fix16_overflow);
    ASSERT_EQ_INT(fix16_log2(-fix16_one), fix16_overflow);
    ASSERT_EQ_INT(fix16_slog2(0), fix16_minimum);
    ASSERT_EQ_INT(fix16_slog2(-fix16_one), fix16_minimum);
    ASSERT_EQ_INT(fix16_log2(fix16_one), 0);
    ASSERT_EQ_INT(fix16_log2(32768L), -65536L);
    ASSERT_EQ_INT(fix16_log2(1), -1048576L);
    for (int shift = 1; shift <= 16; ++shift)
        ASSERT_EQ_INT(fix16_log2(fix16_one >> shift), -fix16_from_int(shift));
    for (int shift = 0; shift < 15; ++shift)
        ASSERT_EQ_INT(fix16_log2((fix16_t)((uint32_t)fix16_one << shift)),
                      fix16_from_int(shift));

    /* Fractional-bit fix16_log2 checks: non-powers of two and values near 1 and 2. */
    static const struct {
        fix16_t input;
        fix16_t expected;
    } log2_cases[] = {
        { 98304L, 38336L },         /* 1.5 */
        { 49152L, -27200L },        /* 0.75 */
        { 196608L, 103872L },       /* 3.0 */
        { 3, -944704L },            /* 3 / 65536 */
        { 32767L, -65539L },        /* 0.5 - 1 LSB */
        { 65534L, -3 },             /* 1.0 - 2 LSB */
        { 65537L, 1 },              /* 1.0 + 1 LSB */
        { 131071L, 65535L },        /* 2.0 - 1 LSB */
#ifdef FIXMATH_NO_ROUNDING
        { 5, -896407L },
        { 32769L, -65534L },
        { 65535L, -2 },             /* 1.0 - 1 LSB */
        { 65538L, 2 },              /* 1.0 + 2 LSB */
        { 131073L, 65536L },        /* 2.0 + 1 LSB */
        { 655360L, 217705L },       /* 10.0 */
        { 0x7FFFFFFFL, 983039L },
#else
        { 5, -896406L },
        { 32769L, -65533L },
        { 65535L, -1 },             /* 1.0 - 1 LSB */
        { 65538L, 3 },              /* 1.0 + 2 LSB */
        { 131073L, 65537L },        /* 2.0 + 1 LSB */
        { 655360L, 217706L },       /* 10.0 */
        { 0x7FFFFFFFL, 983040L },
#endif
    };
    for (size_t i = 0; i < sizeof(log2_cases) / sizeof(log2_cases[0]); ++i)
    {
        fix16_t actual = fix16_log2(log2_cases[i].input);
        double x = fix16_to_dbl(log2_cases[i].input);
        ASSERT_EQ_INT(actual, log2_cases[i].expected);
        ASSERT_NEAR_DOUBLE(log(x) / log(2.0), fix16_to_dbl(actual),
                           fix16_to_dbl(2), "log2(%f)", x);
    }
    return 0;
}
