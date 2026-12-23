#include "tests_basic.h"
#include "tests.h"
#include <float.h>

int test_to_int(void)
{
    const fix16_t inputs[] = {0x7FFF7FFFL, fix16_minimum, 0x00008000L, -0x00008000L, 0x00007FFFL, -0x00007FFFL};
#ifndef FIXMATH_NO_ROUNDING
    const int expected[] = {32767, -32768, 1, -1, 0, 0};
#else
    const int expected[] = {32767, -32768, 0, -1, 0, -1};
#endif
    for (unsigned i = 0; i < sizeof(inputs) / sizeof(inputs[0]); i++)
        ASSERT_EQ_INT(fix16_to_int(inputs[i]), expected[i]);

    // From 32767.5 rounding gives 32768; a 16-bit int saturates to INT_MAX, unchecked with FIXMATH_NO_OVERFLOW.
#if defined(FIXMATH_NO_ROUNDING) || (INT_MAX < 32768 && !defined(FIXMATH_NO_OVERFLOW))
    ASSERT_EQ_INT(fix16_to_int(fix16_maximum), 32767);
    ASSERT_EQ_INT(fix16_to_int(0x7FFF8000L), 32767);
#elif INT_MAX >= 32768
    ASSERT_EQ_INT(fix16_to_int(fix16_maximum), 32768);
    ASSERT_EQ_INT(fix16_to_int(0x7FFF8000L), 32768);
#endif
    return 0;
}

int test_from_float(void)
{
    const fix16_t exact[] = {0, 1, -1, 0x007FFFFF, -0x007FFFFF,
                             0x00800000, -0x00800000, 0x00800001, -0x00800001,
                             0x00FFFFFF, -0x00FFFFFF, 0x7FFFFF80, fix16_minimum};
    for (unsigned i = 0; i < sizeof(exact) / sizeof(exact[0]); i++)
        ASSERT_EQ_INT(fix16_from_float(fix16_to_float(exact[i])), exact[i]);

    // The adjacent binary32 values below and at half a raw unit.
    ASSERT_EQ_INT(fix16_from_float(0x1.fffffep-18f), 0);
    ASSERT_EQ_INT(fix16_from_float(-0x1.fffffep-18f), 0);
#ifndef FIXMATH_NO_ROUNDING
    ASSERT_EQ_INT(fix16_from_float(0x1p-17f), 1);
    ASSERT_EQ_INT(fix16_from_float(-0x1p-17f), -1);
    ASSERT_EQ_INT(fix16_from_float(0x1.000002p-17f), 1);
    ASSERT_EQ_INT(fix16_from_float(-0x1.000002p-17f), -1);
    ASSERT_EQ_INT(fix16_from_float(0x1.8p-16f), 2);
    ASSERT_EQ_INT(fix16_from_float(-0x1.8p-16f), -2);
#else
    ASSERT_EQ_INT(fix16_from_float(0x1p-17f), 0);
    ASSERT_EQ_INT(fix16_from_float(-0x1p-17f), 0);
    ASSERT_EQ_INT(fix16_from_float(0x1.8p-16f), 1);
    ASSERT_EQ_INT(fix16_from_float(-0x1.8p-16f), -1);
#endif
    return 0;
}

int test_from_dbl(void)
{
    // Conversion always rounds, including FIXMATH_NO_ROUNDING builds.
    const fix16_t exact[] = {0, 1, -1, 0x007FFFFFL, -0x007FFFFFL,
                             0x00800000L, -0x00800000L, 0x00800001L, -0x00800001L,
                             0x00FFFFFFL, -0x00FFFFFFL, 0x7FFFFF80L, fix16_minimum};
    for (unsigned i = 0; i < sizeof(exact) / sizeof(exact[0]); i++)
        ASSERT_EQ_INT(fix16_from_dbl(fix16_to_dbl(exact[i])), exact[i]);

    // Largest binary64/binary32 values below half a raw unit.
#if FLT_RADIX == 2 && DBL_MANT_DIG == 53
    ASSERT_EQ_INT(fix16_from_dbl(0x1.fffffffffffffp-18), 0);
    ASSERT_EQ_INT(fix16_from_dbl(-0x1.fffffffffffffp-18), 0);
#elif FLT_RADIX == 2 && DBL_MANT_DIG == 24
    ASSERT_EQ_INT(fix16_from_dbl(0x1.fffffep-18), 0);
    ASSERT_EQ_INT(fix16_from_dbl(-0x1.fffffep-18), 0);
#endif
    ASSERT_EQ_INT(fix16_from_dbl(0x1p-17), 1);
    ASSERT_EQ_INT(fix16_from_dbl(-0x1p-17), -1);
    ASSERT_EQ_INT(fix16_from_dbl(0x1.8p-16), 2);
    ASSERT_EQ_INT(fix16_from_dbl(-0x1.8p-16), -2);
    return 0;
}

int test_abs_short(void)
{
    for (unsigned i = 0; i < TESTCASES_COUNT; ++i)
    {
        fix16_t a      = testcases[i];
        double fa      = fix16_to_dbl(a);
        fix16_t result = fix16_abs(a);
        double fresult = fabs(fa);
        double min     = fix16_to_dbl(fix16_minimum);
        if (fa <= min)
        {
#ifndef FIXMATH_NO_OVERFLOW
            ASSERT_EQ_INT(result, fix16_overflow);
#endif
        }
        else
        {
            ASSERT_NEAR_DOUBLE(fresult, fix16_to_dbl(result),
                               fix16_to_dbl(fix16_eps), "in: %f", fa);
        }
    }
    return 0;
}

int test_abs(void)
{
    TEST(test_abs_short());
    return 0;
}

int test_add_short(void)
{
    for (unsigned i = 0; i < TESTCASES_COUNT; ++i)
    {
        for (unsigned j = 0; j < TESTCASES_COUNT; ++j)
        {
            fix16_t a      = testcases[i];
            fix16_t b      = testcases[j];

            double fa      = fix16_to_dbl(a);
            double fb      = fix16_to_dbl(b);
            double fresult = fa + fb;

            double max = fix16_to_dbl(fix16_maximum);
            double min = fix16_to_dbl(fix16_minimum);
            if ((fa + fb > max) || (fa + fb < min))
            {
#ifndef FIXMATH_NO_OVERFLOW
                ASSERT_EQ_INT(fix16_add(a, b), fix16_overflow);
#endif
            }
            else
            {
                ASSERT_NEAR_DOUBLE(fresult, fix16_to_dbl(fix16_add(a, b)),
                                   fix16_to_dbl(fix16_eps), "%f + %f", fa, fb);
            }
        }
    }
    return 0;
}

#ifndef FIXMATH_NO_OVERFLOW
int test_sadd(void)
{
    ASSERT_EQ_INT(fix16_sadd(0, fix16_minimum), fix16_minimum);
    ASSERT_EQ_INT(fix16_sadd(fix16_minimum, 0), fix16_minimum);
    ASSERT_EQ_INT(fix16_sadd(0, fix16_maximum), fix16_maximum);
    ASSERT_EQ_INT(fix16_sadd(fix16_maximum, 0), fix16_maximum);
    ASSERT_EQ_INT(fix16_sadd(fix16_maximum, 1), fix16_maximum);
    ASSERT_EQ_INT(fix16_sadd(fix16_minimum, -1), fix16_minimum);

    for (unsigned i = 0; i < TESTCASES_COUNT; ++i)
    {
        for (unsigned j = 0; j < TESTCASES_COUNT; ++j)
        {
            int64_t sum = (int64_t)testcases[i] + testcases[j];
            fix16_t expected = (sum > fix16_maximum) ? fix16_maximum :
                              (sum < fix16_minimum) ? fix16_minimum : (fix16_t)sum;
            ASSERT_EQ_INT(fix16_sadd(testcases[i], testcases[j]), expected);
        }
    }
    return 0;
}
#endif

int test_add(void)
{
    TEST(test_add_short());
#ifndef FIXMATH_NO_OVERFLOW
    TEST(test_sadd());
#endif
    return 0;
}

int test_mul_specific(void)
{
    ASSERT_EQ_INT(fix16_mul(fix16_from_int(5), fix16_from_int(5)),
                  fix16_from_int(25));
    ASSERT_EQ_INT(fix16_mul(fix16_from_int(-5), fix16_from_int(5)),
                  fix16_from_int(-25));
    ASSERT_EQ_INT(fix16_mul(fix16_from_int(-5), fix16_from_int(-5)),
                  fix16_from_int(25));
    ASSERT_EQ_INT(fix16_mul(fix16_from_int(5), fix16_from_int(-5)),
                  fix16_from_int(-25));

    ASSERT_EQ_INT(fix16_mul(0, 10), 0);
    ASSERT_EQ_INT(fix16_mul(2, 0x8000), 1);
    ASSERT_EQ_INT(fix16_mul(-2, 0x8000), -1);

    // The cross-product sum can need 33 bits even when the result fits.
    ASSERT_EQ_INT(fix16_mul(-0x7FFF0001, -1), 0x7FFF);
    ASSERT_EQ_INT(fix16_mul(-1, -0x7FFF0001), 0x7FFF);
    ASSERT_EQ_INT(fix16_mul(-0x7FFF7FFF, -1), 0x7FFF);
#ifndef FIXMATH_NO_ROUNDING
    ASSERT_EQ_INT(fix16_mul(3, 0x8000), 2);
    ASSERT_EQ_INT(fix16_mul(2, 0x7FFF), 1);
    ASSERT_EQ_INT(fix16_mul(-2, 0x8001), -1);
    ASSERT_EQ_INT(fix16_mul(-3, 0x8000), -2);
    ASSERT_EQ_INT(fix16_mul(-2, 0x7FFF), -1);
    ASSERT_EQ_INT(fix16_mul(2, 0x8001), 1);
    ASSERT_EQ_INT(fix16_mul(-0x7FFF8001, -1), 0x8000);
    ASSERT_EQ_INT(fix16_mul(-0x7FFF8000, -1), 0x8000);
#else
    ASSERT_EQ_INT(fix16_mul(-0x7FFF8001, -1), 0x7FFF);
    ASSERT_EQ_INT(fix16_mul(-0x7FFF8000, -1), 0x7FFF);
#endif
#ifndef FIXMATH_NO_OVERFLOW
    ASSERT_EQ_INT(fix16_smul(-0x7FFF0001, -1), 0x7FFF);
    ASSERT_EQ_INT(fix16_smul(-1, -0x7FFF0001), 0x7FFF);
    ASSERT_EQ_INT(fix16_mul(0x7FFFFFFF, 0x2FFFF), fix16_overflow);
    ASSERT_EQ_INT(fix16_smul(0x7FFFFFFF, 0x2FFFF), fix16_maximum);
#endif
    return 0;
}

int test_mul_short()
{
    for (unsigned i = 0; i < TESTCASES_COUNT; ++i)
    {
        for (unsigned j = 0; j < TESTCASES_COUNT; ++j)
        {
            fix16_t a      = testcases[i];
            fix16_t b      = testcases[j];
            fix16_t result = fix16_mul(a, b);

            double fa      = fix16_to_dbl(a);
            double fb      = fix16_to_dbl(b);
            double fresult = fa * fb;

            double max = fix16_to_dbl(fix16_maximum);
            double min = fix16_to_dbl(fix16_minimum);

            if (fa * fb > max || fa * fb < min)
            {
#ifndef FIXMATH_NO_OVERFLOW
                ASSERT_EQ_INT(result, fix16_overflow);
#endif
            }
            else
            {
                ASSERT_NEAR_DOUBLE(fresult, fix16_to_dbl(result),
                                   fix16_to_dbl(fix16_eps), "%f * %f", fa, fb);
            }
        }
    }
    return 0;
}

int test_mul_boundaries(void)
{
    ASSERT_EQ_INT(fix16_mul(fix16_maximum, fix16_one), fix16_maximum);
    ASSERT_EQ_INT(fix16_mul(fix16_maximum, -fix16_one), -fix16_maximum);
    ASSERT_EQ_INT(fix16_mul(-fix16_maximum, fix16_one), -fix16_maximum);
    ASSERT_EQ_INT(fix16_mul(-fix16_maximum, -fix16_one), fix16_maximum);
    ASSERT_EQ_INT(fix16_mul(fix16_minimum, fix16_one), fix16_minimum);
    ASSERT_EQ_INT(fix16_mul(fix16_minimum, 0), 0);
    ASSERT_EQ_INT(fix16_mul(0, fix16_minimum), 0);
    ASSERT_EQ_INT(fix16_mul(fix16_maximum, 0), 0);
    ASSERT_EQ_INT(fix16_mul(fix16_minimum, 0x8000L), -0x40000000L);
    ASSERT_EQ_INT(fix16_mul(fix16_minimum, -0x8000L), 0x40000000L);
    ASSERT_EQ_INT(fix16_mul(0x3FFFFFFFL, 0x20000L), 0x7FFFFFFEL);
    ASSERT_EQ_INT(fix16_mul(-0x40000000L, 0x20000L), fix16_minimum);
    ASSERT_EQ_INT(fix16_mul(0x7FFF0000L, 0x10002L), 0x7FFFFFFEL);

    // Half-LSB rounding ties around zero and -1/2 adjustment boundaries.
    ASSERT_EQ_INT(fix16_mul(1, 0x7FFFL), 0);
    ASSERT_EQ_INT(fix16_mul(-1, -0x7FFFL), 0);
#ifndef FIXMATH_NO_ROUNDING
    ASSERT_EQ_INT(fix16_mul(1, 0x8000L), 1);
    ASSERT_EQ_INT(fix16_mul(-1, -0x8000L), 1);
    ASSERT_EQ_INT(fix16_mul(-1, 0x8000L), -1);
    ASSERT_EQ_INT(fix16_mul(1, -0x8000L), -1);
    ASSERT_EQ_INT(fix16_mul(-1, 0x7FFFL), 0);
    ASSERT_EQ_INT(fix16_mul(1, -0x7FFFL), 0);
    ASSERT_EQ_INT(fix16_mul(-1, 0x8001L), -1);
    ASSERT_EQ_INT(fix16_mul(1, -0x8001L), -1);
    ASSERT_EQ_INT(fix16_mul(-1, 1), 0);
    ASSERT_EQ_INT(fix16_mul(1, -1), 0);
    ASSERT_EQ_INT(fix16_mul(1, 0x17FFFL), 1);
    ASSERT_EQ_INT(fix16_mul(-1, 0x17FFFL), -1);
#else
    ASSERT_EQ_INT(fix16_mul(1, 0x8000L), 0);
    ASSERT_EQ_INT(fix16_mul(-1, -0x8000L), 0);
    ASSERT_EQ_INT(fix16_mul(3, 0x8000L), 1);
    ASSERT_EQ_INT(fix16_mul(1, 0x17FFFL), 1);
    ASSERT_EQ_INT(fix16_mul(0x7FFF8000L, 0x10001L), fix16_maximum);
#ifndef FIXMATH_OPTIMIZE_8BIT
    ASSERT_EQ_INT(fix16_mul(-1, 0x8000L), -1);
    ASSERT_EQ_INT(fix16_mul(1, -0x8000L), -1);
    ASSERT_EQ_INT(fix16_mul(-1, 0x7FFFL), -1);
    ASSERT_EQ_INT(fix16_mul(1, -0x7FFFL), -1);
    ASSERT_EQ_INT(fix16_mul(-1, 1), -1);
    ASSERT_EQ_INT(fix16_mul(1, -1), -1);
    ASSERT_EQ_INT(fix16_mul(-3, 0x8000L), -2);
    ASSERT_EQ_INT(fix16_mul(-1, 0x17FFFL), -2);
#else
    ASSERT_EQ_INT(fix16_mul(-1, 0x8000L), 0);
    ASSERT_EQ_INT(fix16_mul(1, -0x8000L), 0);
    ASSERT_EQ_INT(fix16_mul(-1, 0x7FFFL), 0);
    ASSERT_EQ_INT(fix16_mul(1, -0x7FFFL), 0);
    ASSERT_EQ_INT(fix16_mul(-1, 1), 0);
    ASSERT_EQ_INT(fix16_mul(1, -1), 0);
    ASSERT_EQ_INT(fix16_mul(-3, 0x8000L), -1);
    ASSERT_EQ_INT(fix16_mul(-1, 0x17FFFL), -1);
#endif
#endif

#ifndef FIXMATH_NO_OVERFLOW
    ASSERT_EQ_INT(fix16_mul(fix16_minimum, -fix16_one), fix16_overflow);
    ASSERT_EQ_INT(fix16_mul(fix16_minimum, fix16_minimum), fix16_overflow);
    ASSERT_EQ_INT(fix16_mul(fix16_minimum, fix16_maximum), fix16_overflow);
    ASSERT_EQ_INT(fix16_mul(fix16_maximum, fix16_maximum), fix16_overflow);
    ASSERT_EQ_INT(fix16_mul(0x40000000L, 0x20000L), fix16_overflow);
    ASSERT_EQ_INT(fix16_mul(-0x40000001L, 0x20000L), fix16_overflow);
    ASSERT_EQ_INT(fix16_mul(0x7FFF8000L, 0x10002L), fix16_overflow);
    ASSERT_EQ_INT(fix16_mul(-0x7FFF8000L, 0x10002L), fix16_overflow);
#ifndef FIXMATH_NO_ROUNDING
    ASSERT_EQ_INT(fix16_mul(0x7FFF8000L, 0x10001L), fix16_overflow);
    ASSERT_EQ_INT(fix16_mul(-0x7FFF8000L, 0x10001L), fix16_minimum);
#endif
#endif

    return 0;
}

int test_mul(void)
{
    TEST(test_mul_specific());
    TEST(test_mul_boundaries());
    TEST(test_mul_short());
    return 0;
}

int test_div_specific()
{
    ASSERT_EQ_INT(fix16_div(fix16_from_int(15), fix16_from_int(5)),
                  fix16_from_int(3));
    ASSERT_EQ_INT(fix16_div(fix16_from_int(-15), fix16_from_int(5)),
                  fix16_from_int(-3));
    ASSERT_EQ_INT(fix16_div(fix16_from_int(-15), fix16_from_int(-5)),
                  fix16_from_int(3));
    ASSERT_EQ_INT(fix16_div(fix16_from_int(15), fix16_from_int(-5)),
                  fix16_from_int(-3));

#ifndef FIXMATH_NO_ROUNDING
    ASSERT_EQ_INT(fix16_div(0, 10), 0);
    ASSERT_EQ_INT(fix16_div(1, fix16_from_int(2)), 1);
    ASSERT_EQ_INT(fix16_div(-1, fix16_from_int(2)), -1);
    ASSERT_EQ_INT(fix16_div(1, fix16_from_int(-2)), -1);
    ASSERT_EQ_INT(fix16_div(-1, fix16_from_int(-2)), 1);
    ASSERT_EQ_INT(fix16_div(3, fix16_from_int(2)), 2);
    ASSERT_EQ_INT(fix16_div(-3, fix16_from_int(2)), -2);
    ASSERT_EQ_INT(fix16_div(3, fix16_from_int(-2)), -2);
    ASSERT_EQ_INT(fix16_div(-3, fix16_from_int(-2)), 2);
    ASSERT_EQ_INT(fix16_div(2, 0x7FFF), 4);
    ASSERT_EQ_INT(fix16_div(-2, 0x7FFF), -4);
    ASSERT_EQ_INT(fix16_div(2, 0x8001), 4);
    ASSERT_EQ_INT(fix16_div(-2, 0x8001), -4);
#else
    ASSERT_EQ_INT(fix16_div(0, 10), 0);
    ASSERT_EQ_INT(fix16_div(1, fix16_from_int(2)), 0);
    ASSERT_EQ_INT(fix16_div(-1, fix16_from_int(2)), 0);
    ASSERT_EQ_INT(fix16_div(1, fix16_from_int(-2)), 0);
    ASSERT_EQ_INT(fix16_div(-1, fix16_from_int(-2)), 0);
    ASSERT_EQ_INT(fix16_div(3, fix16_from_int(2)), 1);
    ASSERT_EQ_INT(fix16_div(-3, fix16_from_int(2)), -1);
    ASSERT_EQ_INT(fix16_div(3, fix16_from_int(-2)), -1);
    ASSERT_EQ_INT(fix16_div(-3, fix16_from_int(-2)), 1);
#endif

    return 0;
}

int test_div_boundaries()
{
    ASSERT_EQ_INT(fix16_div(0, 0), fix16_minimum);
    ASSERT_EQ_INT(fix16_div(fix16_one, 0), fix16_minimum);
    ASSERT_EQ_INT(fix16_div(-fix16_one, 0), fix16_minimum);
    ASSERT_EQ_INT(fix16_div(fix16_maximum, 0), fix16_minimum);
    ASSERT_EQ_INT(fix16_div(fix16_minimum, 0), fix16_minimum);

    ASSERT_EQ_INT(fix16_div(0, fix16_minimum), 0);
    ASSERT_EQ_INT(fix16_div(0, fix16_maximum), 0);
    ASSERT_EQ_INT(fix16_div(0, -1), 0);
    ASSERT_EQ_INT(fix16_div(fix16_maximum, fix16_one), fix16_maximum);
    ASSERT_EQ_INT(fix16_div(fix16_maximum, -fix16_one), -fix16_maximum);
    ASSERT_EQ_INT(fix16_div(-fix16_maximum, fix16_one), -fix16_maximum);
    ASSERT_EQ_INT(fix16_div(-fix16_maximum, -fix16_one), fix16_maximum);
    ASSERT_EQ_INT(fix16_div(fix16_minimum, fix16_one), fix16_minimum);
    ASSERT_EQ_INT(fix16_div(fix16_minimum, 2 * fix16_one), -0x40000000);
    ASSERT_EQ_INT(fix16_div(fix16_minimum, -2 * fix16_one), 0x40000000);
    ASSERT_EQ_INT(fix16_div(fix16_minimum, fix16_minimum), fix16_one);
    ASSERT_EQ_INT(fix16_div(fix16_maximum, fix16_maximum), fix16_one);
    ASSERT_EQ_INT(fix16_div(fix16_minimum, fix16_maximum), -fix16_one);
    ASSERT_EQ_INT(fix16_div(fix16_minimum, -fix16_maximum), fix16_one);
    ASSERT_EQ_INT(fix16_div(fix16_minimum, -(fix16_one + 1)), 0x7FFF8000);
    ASSERT_EQ_INT(fix16_div(fix16_minimum, 0x100000), -0x08000000);
    ASSERT_EQ_INT(fix16_div(-0x7FFF8000L, 0xFFFFL), fix16_minimum);
    ASSERT_EQ_INT(fix16_div(0x7FFF8000L, -0xFFFFL), fix16_minimum);

    // The seed fraction puts this quotient just below the rounding tie.
    ASSERT_EQ_INT(fix16_div(25, 0x10AAAB), 1);
    ASSERT_EQ_INT(fix16_div(-25, 0x10AAAB), -1);
    ASSERT_EQ_INT(fix16_div(25, -0x10AAAB), -1);
    ASSERT_EQ_INT(fix16_div(-25, -0x10AAAB), 1);

#ifndef FIXMATH_NO_ROUNDING
    ASSERT_EQ_INT(fix16_div(0x7FFF7FFFL, 0xFFFFL), fix16_maximum);
    ASSERT_EQ_INT(fix16_div(-0x7FFF7FFFL, 0xFFFFL), -fix16_maximum);
    ASSERT_EQ_INT(fix16_div(0x7FFF7FFFL, -0xFFFFL), -fix16_maximum);
    ASSERT_EQ_INT(fix16_div(-0x7FFF7FFFL, -0xFFFFL), fix16_maximum);
    ASSERT_EQ_INT(fix16_div(fix16_maximum, fix16_one + 1), 0x7FFF8000);
    ASSERT_EQ_INT(fix16_div(fix16_maximum, 0x100001), 0x07FFFF80);
    ASSERT_EQ_INT(fix16_div(fix16_maximum, 2 * fix16_one), 0x40000000);
    ASSERT_EQ_INT(fix16_div(fix16_maximum, -2 * fix16_one), -0x40000000);
    ASSERT_EQ_INT(fix16_div(fix16_maximum, fix16_minimum), -fix16_one);
#else
    ASSERT_EQ_INT(fix16_div(0x7FFF7FFFL, 0xFFFFL), 0x7FFFFFFEL);
    ASSERT_EQ_INT(fix16_div(-0x7FFF7FFFL, 0xFFFFL), -0x7FFFFFFEL);
    ASSERT_EQ_INT(fix16_div(0x7FFF7FFFL, -0xFFFFL), -0x7FFFFFFEL);
    ASSERT_EQ_INT(fix16_div(-0x7FFF7FFFL, -0xFFFFL), 0x7FFFFFFEL);
    ASSERT_EQ_INT(fix16_div(fix16_maximum, fix16_one + 1), 0x7FFF7FFF);
    ASSERT_EQ_INT(fix16_div(fix16_maximum, 0x100001), 0x07FFFF7F);
    ASSERT_EQ_INT(fix16_div(fix16_maximum, 2 * fix16_one), 0x3FFFFFFF);
    ASSERT_EQ_INT(fix16_div(fix16_maximum, -2 * fix16_one), -0x3FFFFFFF);
    ASSERT_EQ_INT(fix16_div(fix16_maximum, fix16_minimum), -(fix16_one - 1));
#endif

#ifndef FIXMATH_NO_OVERFLOW
    ASSERT_EQ_INT(fix16_div(fix16_maximum, fix16_one / 2), fix16_overflow);
    ASSERT_EQ_INT(fix16_div(-fix16_maximum, fix16_one / 2), fix16_overflow);
    ASSERT_EQ_INT(fix16_div(fix16_minimum, -fix16_one), fix16_overflow);
    ASSERT_EQ_INT(fix16_div(0x7FFF8000L, 0xFFFFL), fix16_overflow);
    ASSERT_EQ_INT(fix16_div(0x7FFF8001L, 0xFFFFL), fix16_overflow);
    ASSERT_EQ_INT(fix16_div(-0x7FFF8001L, 0xFFFFL), fix16_overflow);
    ASSERT_EQ_INT(fix16_div(fix16_minimum, 1), fix16_overflow);
    ASSERT_EQ_INT(fix16_div(fix16_minimum, -1), fix16_overflow);
    ASSERT_EQ_INT(fix16_div(fix16_maximum, 1), fix16_overflow);
    ASSERT_EQ_INT(fix16_div(fix16_maximum, -1), fix16_overflow);
#endif

    return 0;
}

int test_div_short()
{
    for (unsigned i = 0; i < TESTCASES_COUNT; ++i)
    {
        for (unsigned j = 0; j < TESTCASES_COUNT; ++j)
        {
            fix16_t a = testcases[i];
            fix16_t b = testcases[j];
            // We don't require a solution for /0 :)
            if (b == 0)
                continue;
            fix16_t result = fix16_div(a, b);

            double fa      = fix16_to_dbl(a);
            double fb      = fix16_to_dbl(b);
            double fresult = fa / fb;

            double max = fix16_to_dbl(fix16_maximum);
            double min = fix16_to_dbl(fix16_minimum);

            if ((fa / fb) > max || (fa / fb) < min)
            {
#ifndef FIXMATH_NO_OVERFLOW
                ASSERT_EQ_INT(result, fix16_overflow);
#endif
            }
            else
            {
                ASSERT_NEAR_DOUBLE(fresult, fix16_to_dbl(result),
                                   fix16_to_dbl(fix16_eps), "%ld / %ld \n", (long)a, (long)b);
            }
        }
    }
    return 0;
}

int test_div(void)
{
    TEST(test_div_specific());
    TEST(test_div_boundaries());
    TEST(test_div_short());
    return 0;
}

int test_sub_short()
{
    for (unsigned i = 0; i < TESTCASES_COUNT; ++i)
    {
        for (unsigned j = 0; j < TESTCASES_COUNT; ++j)
        {
            fix16_t a      = testcases[i];
            fix16_t b      = testcases[j];

            double fa      = fix16_to_dbl(a);
            double fb      = fix16_to_dbl(b);
            double fresult = fa - fb;

            double max = fix16_to_dbl(fix16_maximum);
            double min = fix16_to_dbl(fix16_minimum);
            if ((fa - fb > max) || (fa - fb < min))
            {
#ifndef FIXMATH_NO_OVERFLOW
                ASSERT_EQ_INT(fix16_sub(a, b), fix16_overflow);
#endif
            }
            else
            {
                ASSERT_NEAR_DOUBLE(fresult, fix16_to_dbl(fix16_sub(a, b)),
                                   fix16_to_dbl(fix16_eps), "%f - %f", fa, fb);
            }
        }
    }
    return 0;
}

int test_sub()
{
    TEST(test_sub_short());
    return 0;
}

int test_mod_short(void)
{
    for (unsigned i = 0; i < TESTCASES_COUNT; ++i)
    {
        for (unsigned j = 0; j < TESTCASES_COUNT; ++j)
        {
            fix16_t a = testcases[i];
            fix16_t b = testcases[j];
            // x % 0 is undefined
            if (b == 0)
            {
                continue;
            }
            fix16_t result = fix16_mod(a, b);

            double fa      = fix16_to_dbl(a);
            double fb      = fix16_to_dbl(b);
            double fresult = fmod(fa, fb);

            ASSERT_EQ_INT(result, fix16_from_dbl(fresult));
        }
    }
    return 0;
}

int test_mod(void)
{
    TEST(test_mod_short());
    return 0;
}
