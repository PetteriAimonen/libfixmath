#include "tests_int64.h"
#include <stdint.h>
#include <stdio.h>

// Keep the native reference type before the emulated header aliases int64_t.
typedef int64_t reference_int64_t;
typedef uint64_t reference_uint64_t;
#include <libfixmath/fixmath.h>

static int32_t reference_hi(reference_int64_t x)
{
    return (int32_t)(x >= 0 ? x / 4294967296LL : -1 - ((-1 - x) / 4294967296LL));
}

static int64_t from_reference(reference_int64_t x)
{
    return int64_const(reference_hi(x), (uint32_t)x);
}

static reference_uint64_t magnitude(reference_int64_t x)
{
    return x < 0 ? 0 - (reference_uint64_t)x : (reference_uint64_t)x;
}

static int check_wide(int64_t actual, reference_int64_t expected, const char *operation, int line)
{
    if (int64_hi(actual) != reference_hi(expected) || int64_lo(actual) != (uint32_t)expected)
    {
        fprintf(stderr, "int64 %s at line %d: got %08lx%08lx, expected %08lx%08lx\n", operation, line,
                (unsigned long)(uint32_t)int64_hi(actual), (unsigned long)int64_lo(actual),
                (unsigned long)(uint32_t)reference_hi(expected), (unsigned long)(uint32_t)expected);
        return 1;
    }
    return 0;
}

#define CHECK_WIDE(actual, expected) do { if (check_wide((actual), (expected), #actual, __LINE__)) return 1; } while (0)

int test_int64(void)
{
    static const int32_t halves[] = {INT32_MIN, -2147418113, -65537, -65536, -32768, -2, -1, 0, 1, 2,
                                    255, 256, 32767, 32768, 65535, 65536, 131072, 1073741824, 2147418111, INT32_MAX};
    static const uint32_t lows[] = {0, 1, 0x7FFFFFFF, 0x80000000, UINT32_MAX};
    static const reference_int64_t values[] = {
        INT64_MIN, INT64_MIN + 1, -4611686018427387904LL, -4294967297LL, -4294967296LL,
        -2147483648LL, -65537, -65536, -1, 0, 1, 32768, 65535, 65536,
        2147483647LL, 2147483648LL, 4294967295LL, 4294967296LL, 4294967297LL,
        1311768464867725876LL, 4611686018427387904LL, INT64_MAX - 1, INT64_MAX
    };
    size_t i, j;
    int shift;

    for (i = 0; i < sizeof(halves) / sizeof(halves[0]); ++i)
    {
        CHECK_WIDE(int64_from_int32(halves[i]), halves[i]);
        for (j = 0; j < sizeof(lows) / sizeof(lows[0]); ++j)
            CHECK_WIDE(int64_const(halves[i], lows[j]), (reference_int64_t)halves[i] * 4294967296LL + lows[j]);
        for (j = 0; j < sizeof(halves) / sizeof(halves[0]); ++j)
            CHECK_WIDE(int64_mul_i32_i32(halves[i], halves[j]), (reference_int64_t)halves[i] * halves[j]);
    }

    for (i = 0; i < sizeof(values) / sizeof(values[0]); ++i)
    {
        reference_int64_t a = values[i];
        int64_t x = from_reference(a);
        if (a != INT64_MIN)
            CHECK_WIDE(int64_neg(x), -a);

        for (j = 0; j < sizeof(values) / sizeof(values[0]); ++j)
        {
            reference_int64_t b = values[j];
            int64_t y = from_reference(b);
            if (!((b > 0 && a > INT64_MAX - b) || (b < 0 && a < INT64_MIN - b)))
                CHECK_WIDE(int64_add(x, y), a + b);
            if (!((b > 0 && a < INT64_MIN + b) || (b < 0 && a > INT64_MAX + b)))
                CHECK_WIDE(int64_sub(x, y), a - b);
            if (int64_cmp_eq(x, y) != (a == b) || int64_cmp_ne(x, y) != (a != b) ||
                int64_cmp_lt(x, y) != (a < b) || int64_cmp_le(x, y) != (a <= b) ||
                int64_cmp_gt(x, y) != (a > b) || int64_cmp_ge(x, y) != (a >= b))
            {
                fprintf(stderr, "int64 comparison failed at i=%lu j=%lu\n", (unsigned long)i, (unsigned long)j);
                return 1;
            }
        }

        // Only exercise representable products and quotients. The oracle never overflows.
        for (j = 0; j < sizeof(halves) / sizeof(halves[0]); ++j)
        {
            int32_t b = halves[j];
            reference_uint64_t limit = ((a < 0) != (b < 0)) ? (reference_uint64_t)INT64_MAX + 1 : INT64_MAX;
            if (b == 0 || magnitude(a) <= limit / magnitude(b))
                CHECK_WIDE(int64_mul_i64_i32(x, b), a * b);
            if (b != 0 && !(a == INT64_MIN && b == -1))
                CHECK_WIDE(int64_div_i64_i32(x, b), a / b);
        }

        for (shift = -63; shift <= 63; ++shift)
        {
            reference_int64_t expected;
            if (shift < 0)
            {
                expected = a >= 0 ? (reference_int64_t)((reference_uint64_t)a >> -shift)
                                  : -1 - (reference_int64_t)((reference_uint64_t)(-1 - a) >> -shift);
            }
            else
            {
                reference_uint64_t limit = a < 0 ? (reference_uint64_t)INT64_MAX + 1 : INT64_MAX;
                int n;
                if (magnitude(a) > (limit >> shift))
                    continue;
                expected = a;
                for (n = 0; n < shift; ++n)
                    expected *= 2;
            }
            CHECK_WIDE(int64_shift(x, (int8_t)shift), expected);
        }
    }
    return 0;
}

#ifdef TEST_INT64_STANDALONE
int main(void)
{
    return test_int64();
}
#endif
