#include "tests_sqrt.h"
#include "tests.h"

int test_sqrt_specific()
{
    ASSERT_EQ_INT(fix16_sqrt(fix16_from_int(16)), fix16_from_int(4));
    ASSERT_EQ_INT(fix16_sqrt(fix16_from_int(100)), fix16_from_int(10));
    ASSERT_EQ_INT(fix16_sqrt(fix16_from_int(1)), fix16_from_int(1));
#ifndef FIXMATH_NO_ROUNDING
    ASSERT_EQ_INT(fix16_sqrt(214748302), 3751499);
    ASSERT_EQ_INT(fix16_sqrt(214748303), 3751499);
    ASSERT_EQ_INT(fix16_sqrt(214748359), 3751499);
    ASSERT_EQ_INT(fix16_sqrt(214748360), 3751500);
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

int test_sqrt_edges()
{
    /* Values around the two rounding-threshold quirks of the original
       implementation, plus negative symmetry and the Int32 endpoints. */
    ASSERT_EQ_INT(fix16_sqrt(0), 0);
    ASSERT_EQ_INT(fix16_sqrt(1), 256);
    ASSERT_EQ_INT(fix16_sqrt(-1), -256);
    ASSERT_EQ_INT(fix16_sqrt(2), 362);
    ASSERT_EQ_INT(fix16_sqrt(-2), -362);
    ASSERT_EQ_INT(fix16_sqrt(fix16_minimum), -11863283);
    ASSERT_EQ_INT(fix16_sqrt(fix16_maximum), 11863283);
#ifndef FIXMATH_NO_ROUNDING
    ASSERT_EQ_INT(fix16_sqrt(-214748302), -3751499);
    ASSERT_EQ_INT(fix16_sqrt(-214748303), -3751499);
    ASSERT_EQ_INT(fix16_sqrt(-214748359), -3751499);
    ASSERT_EQ_INT(fix16_sqrt(-214748360), -3751500);
    ASSERT_EQ_INT(fix16_sqrt(0x3FFFFFFF), 8388608);
    ASSERT_EQ_INT(fix16_sqrt(0x5FFFFFFF), 10273905);
#else
    ASSERT_EQ_INT(fix16_sqrt(214748302), 3751498);
    ASSERT_EQ_INT(fix16_sqrt(214748303), 3751499);
    ASSERT_EQ_INT(fix16_sqrt(214748359), 3751499);
    ASSERT_EQ_INT(fix16_sqrt(214748360), 3751499);
    ASSERT_EQ_INT(fix16_sqrt(-214748302), -3751498);
    ASSERT_EQ_INT(fix16_sqrt(-214748303), -3751499);
    ASSERT_EQ_INT(fix16_sqrt(-214748359), -3751499);
    ASSERT_EQ_INT(fix16_sqrt(-214748360), -3751499);
    ASSERT_EQ_INT(fix16_sqrt(0x3FFFFFFF), 8388607);
    ASSERT_EQ_INT(fix16_sqrt(0x5FFFFFFF), 10273904);
#endif
    return 0;
}

int test_sqrt()
{
    TEST(test_sqrt_specific());
    TEST(test_sqrt_edges());
    TEST(test_sqrt_short());
    return 0;
}
