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
    return 0;
}
