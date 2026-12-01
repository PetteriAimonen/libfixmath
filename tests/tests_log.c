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
    return 0;
}
