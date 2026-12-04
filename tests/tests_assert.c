#include "tests_assert.h"
#include "tests.h"

static int assert_near_double(double a, double b, double eps)
{
    ASSERT_NEAR_DOUBLE(a, b, eps, "Expected assertion status is checked by test_assert_near_double()\n");
    return 0;
}

int test_assert_near_double()
{
    ASSERT_EQ_INT(assert_near_double(1.0, 1.0, 0.5), 0);
    ASSERT_EQ_INT(assert_near_double(1.0, 1.25, 0.5), 0);
    ASSERT_EQ_INT(assert_near_double(1.25, 1.0, 0.5), 0);
    ASSERT_EQ_INT(assert_near_double(1.0, 2.0, 0.5), 1);
    ASSERT_EQ_INT(assert_near_double(2.0, 1.0, 0.5), 1);
    ASSERT_EQ_INT(assert_near_double(1.0, 1.5, 0.5), 1);
    ASSERT_EQ_INT(assert_near_double(1.5, 1.0, 0.5), 1);

    int nan_a = assert_near_double(NAN, 1.0, 0.5);
    int nan_b = assert_near_double(1.0, NAN, 0.5);
    ASSERT_EQ_INT(nan_a, 1);
    ASSERT_EQ_INT(nan_b, 1);
    return 0;
}
