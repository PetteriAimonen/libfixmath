#include "tests_fract32.h"
#include "tests.h"
#include <libfixmath/fract32.h>

int test_fract32(void)
{
#ifndef FIXMATH_NO_64BIT
    ASSERT_EQ_INT(fract32_smul(INT32_MIN, 0), 0);
    ASSERT_EQ_INT(fract32_smul(INT32_MIN, 0x80000000), -1073741824);
    ASSERT_EQ_INT(fract32_smul(INT32_MIN, UINT32_MAX), -INT32_MAX);

    ASSERT_EQ_INT(fract32_smul(0, UINT32_MAX), 0);
    ASSERT_EQ_INT(fract32_smul(7, 0), 0);
    ASSERT_EQ_INT(fract32_smul(-7, 0), 0);
    ASSERT_EQ_INT(fract32_smul(7, 0x80000000), 3);
    ASSERT_EQ_INT(fract32_smul(-7, 0x80000000), -3);
    ASSERT_EQ_INT(fract32_smul(7, UINT32_MAX), 6);
    ASSERT_EQ_INT(fract32_smul(-7, UINT32_MAX), -6);
    ASSERT_EQ_INT(fract32_smul(INT32_MAX, 0x80000000), 1073741823);
    ASSERT_EQ_INT(fract32_smul(INT32_MAX, UINT32_MAX), INT32_MAX - 1);
#endif
    return 0;
}
