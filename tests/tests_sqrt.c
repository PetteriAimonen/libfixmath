#include "tests_sqrt.h"
#include "tests.h"

int test_sqrt_specific()
{
    ASSERT_EQ_INT(fix16_sqrt(0), 0);
    ASSERT_EQ_INT(fix16_sqrt(1), 256);
    ASSERT_EQ_INT(fix16_sqrt(-1), -256);
    ASSERT_EQ_INT(fix16_sqrt(fix16_from_int(16)), fix16_from_int(4));
    ASSERT_EQ_INT(fix16_sqrt(fix16_from_int(100)), fix16_from_int(10));
    ASSERT_EQ_INT(fix16_sqrt(fix16_from_int(1)), fix16_from_int(1));
    /* Regression: 16-bit int targets (e.g. AVR) must not truncate CLZ input. */
    ASSERT_EQ_INT(fix16_sqrt(1048577L), 262144L);
    ASSERT_EQ_INT(fix16_sqrt(-1048577L), -262144L);
    ASSERT_EQ_INT(fix16_sqrt(fix16_maximum), 11863283L);
    ASSERT_EQ_INT(fix16_sqrt(fix16_minimum), -11863283L);
#ifndef FIXMATH_NO_ROUNDING
    ASSERT_EQ_INT(fix16_sqrt(214748302L), 3751499L);
    ASSERT_EQ_INT(fix16_sqrt(214748303L), 3751499L);
    ASSERT_EQ_INT(fix16_sqrt(214748359L), 3751499L);
    ASSERT_EQ_INT(fix16_sqrt(214748360L), 3751500L);
    /* Regression: exact (result + 0.5)^2 adjustment (0x4000 vs 0x8000). */
    ASSERT_EQ_INT(fix16_sqrt(1677798401L), 10486000L);
    ASSERT_EQ_INT(fix16_sqrt(-1677798401L), -10486000L);
    ASSERT_EQ_INT(fix16_sqrt(1677798561L), 10486001L);
    ASSERT_EQ_INT(fix16_sqrt(-1677798561L), -10486001L);
    /* Regression: Newton overshoot r-- correction at 0x3FFFFF00. */
    ASSERT_EQ_INT(fix16_sqrt(0x3FFFFF00L), 8388607L);
    ASSERT_EQ_INT(fix16_sqrt(-0x3FFFFF00L), -8388607L);
#else
    ASSERT_EQ_INT(fix16_sqrt(1677798401L), 10486000L);
    ASSERT_EQ_INT(fix16_sqrt(-1677798401L), -10486000L);
    ASSERT_EQ_INT(fix16_sqrt(1677798561L), 10486000L);
    ASSERT_EQ_INT(fix16_sqrt(-1677798561L), -10486000L);
    /* Regression: Newton overshoot r-- correction at 0x3FFFFF00. */
    ASSERT_EQ_INT(fix16_sqrt(0x3FFFFF00L), 8388606L);
    ASSERT_EQ_INT(fix16_sqrt(-0x3FFFFF00L), -8388606L);
#endif
    return 0;
}

int test_sqrt_short()
{
    for (unsigned i = 0; i < TESTCASES_COUNT; ++i)
    {
        fix16_t a       = testcases[i];
        double  fa      = fix16_to_dbl(a);
        fix16_t result  = fix16_sqrt(a);
        double  fresult = (fa < 0) ? -sqrt(-fa) : sqrt(fa);
        ASSERT_NEAR_DOUBLE(fresult, fix16_to_dbl(result), fix16_to_dbl(1),
                           "in: %f", fa);
    }
    return 0;
}

int test_sqrt()
{
    TEST(test_sqrt_specific());
    TEST(test_sqrt_short());
    return 0;
}
