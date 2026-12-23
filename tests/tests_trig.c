#include "tests_trig.h"
#include "tests.h"
#include <float.h>
#include <stdio.h>

/* Test fix16_asin boundary cases */
int test_asin_boundaries(void)
{
    fix16_t pi_2 = (fix16_pi >> 1);  /* π/2 */

    /* asin(1.0) should return π/2 */
    fix16_t result_pos = fix16_asin(fix16_one);
    ASSERT_NEAR_DOUBLE(fix16_to_dbl(pi_2), fix16_to_dbl(result_pos), 0.001,
                       "asin(1.0) should be π/2");

    /* asin(-1.0) should return -π/2 */
    fix16_t result_neg = fix16_asin(-fix16_one);
    ASSERT_NEAR_DOUBLE(fix16_to_dbl(-pi_2), fix16_to_dbl(result_neg), 0.001,
                       "asin(-1.0) should be -π/2");

    /* asin(0) should return 0 */
    fix16_t result_zero = fix16_asin(0);
    ASSERT_NEAR_DOUBLE(0.0, fix16_to_dbl(result_zero), 0.001,
                       "asin(0) should be 0");

    /* asin(0.5) should return π/6 (~0.5236) */
    fix16_t half = fix16_from_dbl(0.5);
    fix16_t result_half = fix16_asin(half);
    ASSERT_NEAR_DOUBLE(0.5236, fix16_to_dbl(result_half), 0.01,
                       "asin(0.5) should be ~π/6");

    return 0;
}

/* Test fix16_acos boundary cases */
int test_acos_boundaries(void)
{
    /* acos(1.0) should return 0 */
    fix16_t result_pos = fix16_acos(fix16_one);
    ASSERT_NEAR_DOUBLE(0.0, fix16_to_dbl(result_pos), 0.001,
                       "acos(1.0) should be 0");

    /* acos(-1.0) should return π */
    fix16_t result_neg = fix16_acos(-fix16_one);
    ASSERT_NEAR_DOUBLE(fix16_to_dbl(fix16_pi), fix16_to_dbl(result_neg), 0.001,
                       "acos(-1.0) should be π");

    /* acos(0) should return π/2 */
    fix16_t pi_2 = (fix16_pi >> 1);
    fix16_t result_zero = fix16_acos(0);
    ASSERT_NEAR_DOUBLE(fix16_to_dbl(pi_2), fix16_to_dbl(result_zero), 0.001,
                       "acos(0) should be π/2");

    return 0;
}

/* Test fix16_tan boundary cases */
int test_tan_boundaries(void)
{
    /* tan(0) should return 0 */
    fix16_t result_zero = fix16_tan(0);
    ASSERT_NEAR_DOUBLE(0.0, fix16_to_dbl(result_zero), 0.001,
                       "tan(0) should be 0");

    /* tan(π/4) should return 1 */
    fix16_t pi_4 = (fix16_pi >> 2);
    fix16_t result_pi4 = fix16_tan(pi_4);
    ASSERT_NEAR_DOUBLE(1.0, fix16_to_dbl(result_pi4), 0.1,
                       "tan(π/4) should be ~1");

    // Representable tangents on both sides of a pole, including distant turns.
    const fix16_t angles[] = {102688, 102941, 102946, 103199, 17809259, 1498345669, 1498345674};
    const double values[] = {256.290960, 24200.235404, -28594.276834, -256.708738, 26250.103807, 32767.251764, -21845.665875};
    for (size_t i = 0; i < sizeof(angles) / sizeof(angles[0]); ++i)
    {
        ASSERT_NEAR_DOUBLE(values[i], fix16_to_dbl(fix16_tan(angles[i])), 0.25, "tan at raw %ld", (long)angles[i]);
        ASSERT_NEAR_DOUBLE(-values[i], fix16_to_dbl(fix16_tan(-angles[i])), 0.25, "tan at raw %ld", (long)-angles[i]);
    }

    // Outside the pole approximation, use ordinary division even with truncation.
    const fix16_t outside[] = {102685, 103201};
    const double references[] = {253.318959, -254.713251};
    for (size_t i = 0; i < sizeof(outside) / sizeof(outside[0]); ++i)
    {
        fix16_t cosine = fix16_cos(outside[i]);
        ASSERT_EQ_INT(fix16_abs(cosine) > 256, 1);
        fix16_t tangent = fix16_tan(outside[i]);
        ASSERT_EQ_INT(tangent, fix16_div(fix16_sin(outside[i]), cosine));
        // Near the cutoff, truncating fast sine can lose two raw units in the positive cosine.
        ASSERT_NEAR_DOUBLE(references[i], fix16_to_dbl(tangent), references[i] > 0 ? 2.0 : 0.5, "tan at raw %ld", (long)outside[i]);
    }

    // Saturate on the correct side of a pole, even when cosine rounds to zero.
#ifndef FIXMATH_NO_OVERFLOW
    const fix16_t poles[] = {102943, 102944, 308831, 308832, 16573937, 378729902, 1498345671, 1498345672, 1498345673};
    const fix16_t expected[] = {fix16_maximum, fix16_minimum, fix16_maximum, fix16_minimum,
                               fix16_minimum, fix16_minimum, fix16_maximum, fix16_minimum, fix16_minimum};
    for (size_t i = 0; i < sizeof(poles) / sizeof(poles[0]); ++i)
    {
        ASSERT_EQ_INT(fix16_tan(poles[i]), expected[i]);
        ASSERT_EQ_INT(fix16_tan(-poles[i]), expected[i] == fix16_maximum ? fix16_minimum : fix16_maximum);
    }
#endif

    return 0;
}

// Error bounds in raw units that hold for every input
#if defined(FIXMATH_SIN_LUT)
#define SIN_EPS 2
#elif defined(FIXMATH_FAST_SIN)
#define SIN_EPS 32
#else
#define SIN_EPS 4
#endif

static int check_sin_cos_tan(fix16_t a)
{
    fix16_t s = fix16_sin(a), c = fix16_cos(a);
    ASSERT_EQ_INT(fix16_clamp(s, -fix16_one, fix16_one), s);
    ASSERT_EQ_INT(fix16_clamp(c, -fix16_one, fix16_one), c);
#if DBL_MANT_DIG < 32
    if (a < -16777216 || a > 16777216)
    {
        // A 24-bit double loses input phase here. Independent 65-digit references
        // are in 1/256-raw units; the extra unit keeps the same strict tolerances.
        static const int32_t refs[][4] = {
            {fix16_maximum, 15566751, 6257096, 0},
            {fix16_minimum, -15566846, 6256859, 0},
            {831858892, 15137844, 7233301, 0},
            {574794913, -10184797, 13332100, -12816626},
            {2147272293, -14991306, -7532312, 0},
            {-469161054, -12715563, -10944836, 19491545},
            {-961611615, -16371726, -3666275, 0},
            {1841960234, 16518031, 2937623, 0},
            {1992698389, 16213829, -4311234, 0},
            {520485404, 516010, 16769279, 516255},
            {560523116, 16720832, 1374319, 0},
            {-2094993050, 16376462, -3645062, 0},
            {-876897543, 5776920, -15751259, -6153200},
            {-67813629, 15446829, -6547552, 0},
            {2146227091, 12765150, 10886962, 19671574},
            {509861939, 16131101, 4611133, 0},
            {-1073573657, -15446842, 6547522, 0}
        };
        size_t i;
        for (i = 0; i < sizeof(refs) / sizeof(refs[0]); ++i)
        {
            if (refs[i][0] != a)
                continue;
            ASSERT_EQ_INT(delta(s * 256, refs[i][1]) + 1 < (int32_t)SIN_EPS * 256, 1);
            ASSERT_EQ_INT(delta(c * 256, refs[i][2]) + 1 < (int32_t)SIN_EPS * 256, 1);
            if (refs[i][2] <= -8388608 || refs[i][2] >= 8388608)
            {
                fix16_t t = fix16_tan(a);
                ASSERT_EQ_INT(fix16_clamp(t, -2 * fix16_one, 2 * fix16_one), t);
                ASSERT_EQ_INT(delta(t * 256, refs[i][3]) + 1 < (int32_t)(6 * SIN_EPS) * 256, 1);
            }
            return 0;
        }
        ASSERT_EQ_INT(i < sizeof(refs) / sizeof(refs[0]), 1);
    }
#endif
    double fa = fix16_to_dbl(a);
    ASSERT_NEAR_DOUBLE(sin(fa), fix16_to_dbl(s), fix16_to_dbl(SIN_EPS), "sin(%f)", fa);
    ASSERT_NEAR_DOUBLE(cos(fa), fix16_to_dbl(c), fix16_to_dbl(SIN_EPS), "cos(%f)", fa);
    // With |cos| >= 1/2, the quotient amplifies their errors less than 6 times.
    if (fabs(cos(fa)) >= 0.5)
        ASSERT_NEAR_DOUBLE(tan(fa), fix16_to_dbl(fix16_tan(a)),
                           fix16_to_dbl(6 * SIN_EPS), "tan(%f)", fa);
    return 0;
}

static int test_sin_cos_tan_accuracy(void)
{
    // Both sides of k * pi / 2 for k = 1..4, where reduction switches branches
    const fix16_t edges[] = {102943, 102944, 205887, 205888, 308831, 308832, 411774, 411775};
    for (size_t i = 0; i < sizeof(edges) / sizeof(edges[0]); ++i)
        if (check_sin_cos_tan(edges[i]) || check_sin_cos_tan(-edges[i]))
            return 1;
    for (unsigned i = 0; i < TESTCASES_COUNT; ++i)
        if (check_sin_cos_tan(testcases[i]))
            return 1;
    // Cosine must be even with both rounding and truncation.
    ASSERT_EQ_INT(fix16_cos(17809259), fix16_cos(-17809259));
    ASSERT_EQ_INT(fix16_cos(215461180), fix16_cos(-215461180));
#if !defined(FIXMATH_FAST_SIN) && !defined(FIXMATH_SIN_LUT)
    // Preserve exact rounding behavior across 64-bit, 32-bit, and 8-bit mul modes.
#if defined(FIXMATH_OPTIMIZE_8BIT) && defined(FIXMATH_NO_ROUNDING)
    ASSERT_EQ_INT(fix16_sin(-2954), -2954);
    ASSERT_EQ_INT(fix16_tan(105898L), -1452463L);
#elif defined(FIXMATH_NO_ROUNDING)
    ASSERT_EQ_INT(fix16_sin(-2954), -2953);
    ASSERT_EQ_INT(fix16_tan(105898L), -1452955L);
#else
    ASSERT_EQ_INT(fix16_sin(-2954), -2953);
    ASSERT_EQ_INT(fix16_tan(105898L), -1452977L);
#endif
#endif
    // Volatile calls keep the const attributes from removing the cache checks.
    fix16_t (*volatile sin_call)(fix16_t) = fix16_sin;
    fix16_t (*volatile cos_call)(fix16_t) = fix16_cos;
    // These principal inputs differ by 131072 raw and collide in the sine cache.
    for (fix16_t a = -98304; a <= -32768; a += 32768)
    {
        fix16_t c = cos_call(a), s = sin_call(a);
        (void)sin_call(a + 131072);
        ASSERT_EQ_INT(sin_call(a), s);
        ASSERT_EQ_INT(cos_call(a), c);
    }
    return 0;
}

/* Test fix16_atan2 boundary cases */
int test_atan2_boundaries(void)
{
    fix16_t pi = fix16_pi;
    fix16_t pi_2 = (fix16_pi >> 1);

    /* atan2(0, 1) = 0 */
    fix16_t result_01 = fix16_atan2(0, fix16_one);
    ASSERT_NEAR_DOUBLE(0.0, fix16_to_dbl(result_01), 0.01,
                       "atan2(0, 1) should be 0");

    /* atan2(1, 0) = π/2 */
    fix16_t result_10 = fix16_atan2(fix16_one, 0);
    ASSERT_NEAR_DOUBLE(fix16_to_dbl(pi_2), fix16_to_dbl(result_10), 0.01,
                       "atan2(1, 0) should be π/2");

    /* atan2(0, -1) = π */
    fix16_t result_0n1 = fix16_atan2(0, -fix16_one);
    ASSERT_NEAR_DOUBLE(fix16_to_dbl(pi), fix16_to_dbl(result_0n1), 0.01,
                       "atan2(0, -1) should be π");

    /* atan2(-1, 0) = -π/2 */
    fix16_t result_n10 = fix16_atan2(-fix16_one, 0);
    ASSERT_NEAR_DOUBLE(-fix16_to_dbl(pi_2), fix16_to_dbl(result_n10), 0.01,
                       "atan2(-1, 0) should be -π/2");

    /* atan2(0, 0) is mathematically undefined.
     * We follow a common convention and return 0.
     */
    fix16_t result_00 = fix16_atan2(0, 0);
    ASSERT_NEAR_DOUBLE(0.0, fix16_to_dbl(result_00), 0.001,
                       "atan2(0, 0) should return 0");

    /* Large-coordinate scaling paths (>> 1 and >> 2), including fix16_minimum. */
    ASSERT_NEAR_DOUBLE(fix16_to_dbl(PI_DIV_4),
                       fix16_to_dbl(fix16_atan2(fix16_maximum, fix16_maximum)),
                       0.01, "atan2(max, max) should be π/4");
    ASSERT_NEAR_DOUBLE(fix16_to_dbl(-THREE_PI_DIV_4),
                       fix16_to_dbl(fix16_atan2(fix16_minimum, fix16_minimum)),
                       0.01, "atan2(min, min) should be -3π/4");
    ASSERT_NEAR_DOUBLE(fix16_to_dbl(-PI_DIV_4),
                       fix16_to_dbl(fix16_atan2(fix16_minimum, fix16_maximum)),
                       0.01, "atan2(min, max) should be -π/4");
    ASSERT_NEAR_DOUBLE(fix16_to_dbl(THREE_PI_DIV_4),
                       fix16_to_dbl(fix16_atan2(fix16_maximum, fix16_minimum)),
                       0.01, "atan2(max, min) should be 3π/4");
    ASSERT_NEAR_DOUBLE(fix16_to_dbl(-pi_2),
                       fix16_to_dbl(fix16_atan2(fix16_minimum, 0)),
                       0.01, "atan2(min, 0) should be -π/2");
    ASSERT_NEAR_DOUBLE(fix16_to_dbl(pi),
                       fix16_to_dbl(fix16_atan2(0, fix16_minimum)),
                       0.01, "atan2(0, min) should be π");

    return 0;
}

static int test_sin_parabola_domain(void)
{
    // Angles folded to [-pi/2, pi/2] in raw units, computed independently with full-precision pi.
    const fix16_t inputs[] = {
        fix16_pi + 1, -fix16_pi - 1, fix16_pi * 2, -fix16_pi * 2,
        fix16_pi * 3, -fix16_pi * 3, fix16_minimum, fix16_maximum, 2058871000, 2147403458
    };
#ifndef FIXMATH_NO_ROUNDING
    const fix16_t reduced[] = {-1, 1, -1, 1, 1, -1, -77898, 77897, -3161, -2292};
#else
    const fix16_t reduced[] = {0, 0, 0, 0, 1, -1, -77897, 77896, -3161, -2292};
#endif
    for (size_t i = 0; i < sizeof(inputs) / sizeof(inputs[0]); ++i)
        ASSERT_EQ_INT(fix16_sin_parabola(inputs[i]), fix16_sin_parabola(reduced[i]));

    // Evaluate the two parabola approximations at the true phase, in raw units.
#ifdef FIXMATH_FAST_SIN
    const double expected = -3963.482137;
#else
    const double expected = -3125.631882;
#endif
    ASSERT_NEAR_DOUBLE(expected, (double)fix16_sin_parabola(2058871000), 3.0, "parabola at a large angle");
    ASSERT_EQ_INT(fix16_sin_parabola(0), 0);
    ASSERT_EQ_INT(fix16_sin_parabola(fix16_pi >> 1), fix16_one);
    ASSERT_EQ_INT(fix16_sin_parabola(-(fix16_pi >> 1)), -fix16_one);
    return 0;
}

int test_trig(void)
{
    TEST(test_sin_parabola_domain());
    TEST(test_asin_boundaries());
    TEST(test_acos_boundaries());
    TEST(test_tan_boundaries());
    TEST(test_sin_cos_tan_accuracy());
    TEST(test_atan2_boundaries());
    return 0;
}
