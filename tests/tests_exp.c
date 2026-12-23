#include "tests_exp.h"
#include "tests.h"

// Integer oracle: floor(65536*exp(x)) and floor(6553600*exp(-x)), x=input/65536.
// Avoid a double reference: AVR double has only 24 significant bits.
static const struct {
    fix16_t input, positive, negative;
} cases[] = {
    {     1,      65537, 6553500},
    {     2,      65538, 6553400},
    {     3,      65539, 6553300},
    { 32768,     108050, 3974959},
    { 45426,     131071, 3276804},
    { 45427,     131073, 3276754},
    { 65535,     178142, 2410971},
    { 65536,     178145, 2410934},
    { 65537,     178148, 2410897},
    { 90852,     262143, 1638404},
    { 90853,     262147, 1638379},
    { 98304,     293711, 1462305},
    {131072,     484249,  886933},
    {136278,     524285,  819203},
    {136279,     524293,  819191},
    {163840,     798391,  537952},
    {181704,    1048570,  409602},
    {181705,    1048586,  409596},
    {196608,    1316325,  326284},
    {227130,    2097137,  204801},
    {227131,    2097169,  204798},
    {229376,    2170254,  197901},
    {262144,    3578144,  120033},
    {272556,    4194268,  102400},
    {272557,    4194332,  102399},
    {294912,    5899362,   72803},
    {317982,    8388524,   51200},
    {317983,    8388652,   51199},
    {327680,    9726404,   44157},
    {360448,   16036130,   26783},
    {363408,   16777024,   25600},
    {363409,   16777280,   25599},
    {393216,   26439109,   16244},
    {408834,   33554000,   12800},
    {408835,   33554512,   12799},
    {425984,   43590722,    9852},
    {454260,   67107905,    6400},
    {454261,   67108929,    6399},
    {458752,   71868950,    5976},
    {491520,  118491867,    3624},
    {499687,  134217666,    3200},
    {499688,  134219714,    3199},
    {524288,  195360062,    2198},
    {545113,  268434950,    1600},
    {545114,  268439046,    1599},
    {557056,  322094290,    1333},
    {589824,  531043708,     808},
    {590539,  536869133,     800},
    {590540,  536877325,     799},
    {622592,  875543057,     490},
    {635965, 1073736732,     400},
    {635966, 1073753116,     399},
    {655359, 1443504436,     297},
    {655360, 1443526462,     297},
    {655361, 1443548488,     297},
    {655362, 1443570515,     297},
    {681388, 2147372096,     200},
    {681389, 2147404862,     200},
    {681390, 2147437629,     200}
};

// The public declaration is const; a volatile pointer keeps cache-order calls.
static fix16_t (*volatile exp_call)(fix16_t) = fix16_exp;

static int check_exp(fix16_t input, fix16_t expected)
{
#ifdef FIXMATH_NO_ROUNDING
    int bound = (input < 0) ? 102 : 64;
#else
    int bound = (input < 0) ? 101 : 82;
#endif
    fix16_t result = exp_call(input);
    if (input < 0)
    {
        ASSERT_EQ_INT((result >= 0) && (result <= fix16_one), 1);
        result *= 100;
    }
    // For expected=floor(reference), these integer comparisons are equivalent
    // to abs(result-reference)<bound. The bounds are implementation-specific,
    // not a documented API guarantee: 82/64 positive, 1.01/1.02 negative raw.
    if ((result < expected - (bound - 1)) || (result > expected + bound))
    {
        fprintf(stderr, "exp(%ld raw): result %ld, expected floor %ld, bound %d\n",
                (long)input, (long)result, (long)expected, bound);
        return 1;
    }
    return 0;
}

static int test_exp_saturation(void)
{
    ASSERT_EQ_INT(fix16_exp(0) == fix16_one, 1);
    ASSERT_EQ_INT(fix16_exp(fix16_one) == fix16_e, 1);
    ASSERT_EQ_INT(fix16_exp(fix16_from_int(2)), 484249);
    ASSERT_EQ_INT(fix16_exp(681391) == fix16_maximum, 1);
    ASSERT_EQ_INT(fix16_exp(fix16_maximum) == fix16_maximum, 1);
    ASSERT_EQ_INT(fix16_exp(-772243) == 0, 1);
    ASSERT_EQ_INT(fix16_exp(fix16_minimum) == 0, 1);
    return 0;
}

static int test_exp_range(void)
{
    // Both sides of every ln(2) reduction step, half steps, and upper limits.
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i)
        if (check_exp(cases[i].input, cases[i].positive)
            || check_exp(-cases[i].input, cases[i].negative))
            return 1;
    if (check_exp(-772240, 50) || check_exp(-772241, 50) || check_exp(-772242, 50))
        return 1;
    return 0;
}

static int test_exp_cache(void)
{
    // x and -x share a cache slot at multiples of 0.5. Repeated calls read
    // back the cached value, alternating signs replace it.
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i)
    {
        fix16_t x = cases[i].input;
        if ((x & 0x7FFF) == 0)
            if (check_exp(-x, cases[i].negative) || check_exp(-x, cases[i].negative)
                || check_exp(x, cases[i].positive) || check_exp(x, cases[i].positive)
                || check_exp(-x, cases[i].negative))
                return 1;
    }
    return 0;
}

int test_exp(void)
{
    TEST(test_exp_saturation());
    TEST(test_exp_range());
    TEST(test_exp_cache());
    return 0;
}
