#include "../tests.h"

unsigned stack_depth = 0;

template <typename T>
static int test_add_sub_operand(const T &rhs, fix16_t converted)
{
    const fix16_t inputs[] = {
        -F16(7.5), 0, F16(7.5),
        fix16_minimum, fix16_minimum + 1, fix16_maximum - 1, fix16_maximum
    };

    for (unsigned i = 0; i < sizeof(inputs) / sizeof(inputs[0]); ++i)
    {
        const Fix16 lhs(inputs[i]);
#ifdef FIXMATH_NO_OVERFLOW
        // The unchecked C helpers require representable sums and differences.
        const int64_t sum = (int64_t)inputs[i] + converted;
        if (sum >= fix16_minimum && sum <= fix16_maximum)
#endif
        {
#if defined(FIXMATH_SATURATING_ARITHMETIC) && !defined(FIXMATH_NO_OVERFLOW)
            const fix16_t expected = fix16_sadd(inputs[i], converted);
#else
            const fix16_t expected = fix16_add(inputs[i], converted);
#endif
            Fix16 compound = lhs;
            Fix16 &added = (compound += rhs);
            ASSERT_EQ_INT(&added == &compound, 1);
            ASSERT_EQ_INT(compound.value, expected);
            ASSERT_EQ_INT((lhs + rhs).value, expected);
        }

#ifdef FIXMATH_NO_OVERFLOW
        const int64_t difference = (int64_t)inputs[i] - converted;
        if (difference >= fix16_minimum && difference <= fix16_maximum)
#endif
        {
#if defined(FIXMATH_SATURATING_ARITHMETIC) && !defined(FIXMATH_NO_OVERFLOW)
            const fix16_t expected = fix16_ssub(inputs[i], converted);
#else
            const fix16_t expected = fix16_sub(inputs[i], converted);
#endif
            Fix16 compound = lhs;
            Fix16 &subtracted = (compound -= rhs);
            ASSERT_EQ_INT(&subtracted == &compound, 1);
            ASSERT_EQ_INT(compound.value, expected);
            ASSERT_EQ_INT((lhs - rhs).value, expected);
        }
        ASSERT_EQ_INT(lhs.value, inputs[i]);
    }
    return 0;
}

static int test_add_sub()
{
    TEST(test_add_sub_operand(Fix16(0), 0));
    TEST(test_add_sub_operand(Fix16(1), 1));
    TEST(test_add_sub_operand(Fix16(-1), -1));
    TEST(test_add_sub_operand(Fix16(fix16_minimum), fix16_minimum));
    TEST(test_add_sub_operand(Fix16(fix16_maximum), fix16_maximum));
    TEST(test_add_sub_operand(fix16_t(0), 0));
    TEST(test_add_sub_operand(fix16_t(1), 1));
    TEST(test_add_sub_operand(fix16_t(-1), -1));
    TEST(test_add_sub_operand(fix16_minimum, fix16_minimum));
    TEST(test_add_sub_operand(fix16_maximum, fix16_maximum));
    TEST(test_add_sub_operand(int16_t(-32768), fix16_minimum));
    TEST(test_add_sub_operand(int16_t(32767), fix16_from_int(32767)));
    TEST(test_add_sub_operand(Fix16(fix16_one), fix16_one));
    TEST(test_add_sub_operand(Fix16(-fix16_one), -fix16_one));
    TEST(test_add_sub_operand(fix16_one, fix16_one));
    TEST(test_add_sub_operand(-fix16_one, -fix16_one));
    TEST(test_add_sub_operand(1.25, fix16_from_dbl(1.25)));
    TEST(test_add_sub_operand(-1.25, fix16_from_dbl(-1.25)));
    TEST(test_add_sub_operand(1.25f, fix16_from_float(1.25f)));
    TEST(test_add_sub_operand(-1.25f, fix16_from_float(-1.25f)));
    TEST(test_add_sub_operand(int16_t(1), fix16_from_int(1)));
    TEST(test_add_sub_operand(int16_t(-1), fix16_from_int(-1)));
    return 0;
}

#ifndef FIXMATH_NO_OVERFLOW
template <typename T>
static int test_ssub_operand(const T &rhs, fix16_t converted)
{
    const fix16_t inputs[] = {fix16_minimum, -fix16_one, 0, fix16_one, fix16_maximum};
    for (unsigned i = 0; i < sizeof(inputs) / sizeof(inputs[0]); ++i)
    {
        const Fix16 lhs(inputs[i]);
        ASSERT_EQ_INT(lhs.ssub(rhs).value, fix16_ssub(inputs[i], converted));
        ASSERT_EQ_INT(lhs.value, inputs[i]);
    }
    return 0;
}

static int test_ssub()
{
    TEST(test_ssub_operand(Fix16(fix16_minimum), fix16_minimum));
    TEST(test_ssub_operand(fix16_minimum, fix16_minimum));
    TEST(test_ssub_operand(-32768.0, fix16_from_dbl(-32768.0)));
    TEST(test_ssub_operand(-32768.0f, fix16_from_float(-32768.0f)));
    TEST(test_ssub_operand(int16_t(-32768), fix16_from_int(-32768)));
    TEST(test_ssub_operand(Fix16(fix16_one), fix16_one));
    TEST(test_ssub_operand(fix16_one, fix16_one));
    TEST(test_ssub_operand(1.25, fix16_from_dbl(1.25)));
    TEST(test_ssub_operand(1.25f, fix16_from_float(1.25f)));
    TEST(test_ssub_operand(int16_t(1), fix16_from_int(1)));
    return 0;
}
#endif

static int test_int16_mul()
{
    const fix16_t inputs[] = {
        0, 1, -1, 3, -3, F16(2.5), -F16(2.5),
        F16(20000), -F16(20000), fix16_minimum, fix16_maximum
    };
    const int16_t factors[] = {0, 1, -1, 2, -2, -32768, 32767};

    for (unsigned i = 0; i < sizeof(inputs) / sizeof(inputs[0]); ++i)
    {
        for (unsigned j = 0; j < sizeof(factors) / sizeof(factors[0]); ++j)
        {
#ifdef FIXMATH_NO_OVERFLOW
            // Only representable results are part of unchecked arithmetic's contract.
            const int64_t product = (int64_t)inputs[i] * factors[j];
            if (product < fix16_minimum || product > fix16_maximum)
                continue;
#endif
            const Fix16 lhs(inputs[i]);
            const fix16_t converted = fix16_from_int(factors[j]);
#if defined(FIXMATH_SATURATING_ARITHMETIC) && !defined(FIXMATH_NO_OVERFLOW)
            const fix16_t expected = fix16_smul(inputs[i], converted);
#else
            const fix16_t expected = fix16_mul(inputs[i], converted);
#endif
            Fix16 compound = lhs;
            Fix16 &multiplied = (compound *= factors[j]);
            ASSERT_EQ_INT(&multiplied == &compound, 1);
            ASSERT_EQ_INT(compound.value, expected);
            ASSERT_EQ_INT((lhs * factors[j]).value, expected);
            ASSERT_EQ_INT(lhs.value, inputs[i]);
        }
    }
    return 0;
}

static int test_int16_div()
{
    const fix16_t inputs[] = {
        3, -3, 0, 1, -1, F16(2.5), -F16(2.5),
        F16(20000), -F16(20000), fix16_minimum, fix16_maximum
    };
    const int16_t divisors[] = {2, -2, 3, -3, 1, -1, -32768, 32767, 0};

    for (unsigned i = 0; i < sizeof(inputs) / sizeof(inputs[0]); ++i)
    {
        for (unsigned j = 0; j < sizeof(divisors) / sizeof(divisors[0]); ++j)
        {
#ifdef FIXMATH_NO_OVERFLOW
            if (inputs[i] == fix16_minimum && divisors[j] == -1)
                continue;
#endif
            const Fix16 lhs(inputs[i]);
            const fix16_t converted = fix16_from_int(divisors[j]);
#if defined(FIXMATH_SATURATING_ARITHMETIC) && !defined(FIXMATH_NO_OVERFLOW)
            const fix16_t expected = fix16_sdiv(inputs[i], converted);
#else
            const fix16_t expected = fix16_div(inputs[i], converted);
#endif
            Fix16 compound = lhs;
            Fix16 &divided = (compound /= divisors[j]);
            ASSERT_EQ_INT(&divided == &compound, 1);
            ASSERT_EQ_INT(compound.value, expected);
            ASSERT_EQ_INT((lhs / divisors[j]).value, expected);
            ASSERT_EQ_INT(lhs.value, inputs[i]);
        }
    }
    return 0;
}

int main(int argc, char *argv[])
{
    printf("\033[1;34m\nC++ VARIANT: \033[39m" STR2(PREFIX) "\033[0m\n");
    if (argc > 1)
    {
#ifndef FIXMATH_NO_OVERFLOW
        if (strcmp(argv[1], "ssub") == 0)
            return test_ssub();
#endif
        if (strcmp(argv[1], "add_sub") == 0)
            return test_add_sub();
        if (strcmp(argv[1], "int16_mul") == 0)
            return test_int16_mul();
        if (strcmp(argv[1], "int16_div") == 0)
            return test_int16_div();
        return 1;
    }
#ifndef FIXMATH_NO_OVERFLOW
    TEST(test_ssub());
#endif
    TEST(test_add_sub());
    TEST(test_int16_mul());
    TEST(test_int16_div());
    return 0;
}
