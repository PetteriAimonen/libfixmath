#include "tests_str.h"
#include "tests.h"

int test_str_to()
{
    char buf[13];
    fix16_to_str(fix16_from_dbl(1234.5678), buf, 4);
    ASSERT_EQ_STR(buf, "1234.5678");

    fix16_to_str(fix16_from_dbl(-1234.5678), buf, 4);
    ASSERT_EQ_STR(buf, "-1234.5678");

    fix16_to_str(0, buf, 0);
    ASSERT_EQ_STR(buf, "0");

    fix16_to_str(fix16_from_dbl(0.9), buf, 0);
    ASSERT_EQ_STR(buf, "1");

    fix16_to_str(1, buf, 5);
    ASSERT_EQ_STR(buf, "0.00002");

    fix16_to_str(-1, buf, 5);
    ASSERT_EQ_STR(buf, "-0.00002");

    fix16_to_str(65535, buf, 5);
    ASSERT_EQ_STR(buf, "0.99998");

    fix16_to_str(65535, buf, 4);
    ASSERT_EQ_STR(buf, "1.0000");

    fix16_to_str(fix16_maximum, buf, 5);
    ASSERT_EQ_STR(buf, "32767.99998");

    fix16_to_str(fix16_minimum, buf, 5);
    ASSERT_EQ_STR(buf, "-32768.00000");

    return 0;
}

int test_str_from_basic()
{
    ASSERT_EQ_INT(fix16_from_str("1234.5678"), fix16_from_dbl(1234.5678));
    ASSERT_EQ_INT(fix16_from_str("-1234.5678"), fix16_from_dbl(-1234.5678));
    ASSERT_EQ_INT(fix16_from_str("   +1234,56780   "),
                  fix16_from_dbl(1234.5678));

    ASSERT_EQ_INT(fix16_from_str("0"), 0);
    ASSERT_EQ_INT(fix16_from_str("1"), fix16_one);
    ASSERT_EQ_INT(fix16_from_str("1.0"), fix16_one);
    ASSERT_EQ_INT(fix16_from_str("1.0000000000"), fix16_one);

    ASSERT_EQ_INT(fix16_from_str("0.00002"), 1);
#ifdef FIXMATH_NO_ROUNDING
    ASSERT_EQ_INT(fix16_from_str("0.99998"), 65534);
    ASSERT_EQ_INT(fix16_from_str("32767.99998"), fix16_maximum - 1);
#else
    ASSERT_EQ_INT(fix16_from_str("0.99998"), 65535);
    ASSERT_EQ_INT(fix16_from_str("32767.99998"), fix16_maximum);
#endif
    ASSERT_EQ_INT(fix16_from_str("-32768.00000"), fix16_minimum);

    return 0;
}

int test_str_from_leading_zeroes()
{
    ASSERT_EQ_INT(fix16_from_str("000001"), fix16_one);
    ASSERT_EQ_INT(fix16_from_str("000000"), 0);
    ASSERT_EQ_INT(fix16_from_str("+000001.5"), 98304);
    ASSERT_EQ_INT(fix16_from_str("-000001,5"), -98304);

    char buf[256];
    memset(buf, '0', sizeof(buf));
    buf[sizeof(buf) - 1] = '\0';
    ASSERT_EQ_INT(fix16_from_str(buf), 0);
    strcpy(buf + sizeof(buf) - sizeof("32767.99999"), "32767.99999");
    ASSERT_EQ_INT(fix16_from_str(buf), fix16_maximum);
    buf[0] = '-';
    ASSERT_EQ_INT(fix16_from_str(buf), -fix16_maximum);
    strcpy(buf + sizeof(buf) - sizeof("32768.00000"), "32768.00000");
    ASSERT_EQ_INT(fix16_from_str(buf), fix16_minimum);

#ifndef FIXMATH_NO_OVERFLOW
    buf[0] = '+';
    ASSERT_EQ_INT(fix16_from_str(buf), fix16_overflow);
    buf[0] = '-';
    strcpy(buf + sizeof(buf) - sizeof("32769.00000"), "32769.00000");
    ASSERT_EQ_INT(fix16_from_str(buf), fix16_overflow);
    ASSERT_EQ_INT(fix16_from_str("000004294967296"), fix16_overflow);
    ASSERT_EQ_INT(fix16_from_str("18446744073709551616"), fix16_overflow);
#endif
    return 0;
}

int test_str_from_syntax()
{
    ASSERT_EQ_INT(fix16_from_str(" \t\r\n\v\f+1.5 \t\r\n\v\f"), 98304);
    ASSERT_EQ_INT(fix16_from_str("1."), fix16_one);
    ASSERT_EQ_INT(fix16_from_str("1,"), fix16_one);
    ASSERT_EQ_INT(fix16_from_str("1.0000000000 \t"), fix16_one);
#ifdef FIXMATH_NO_ROUNDING
    ASSERT_EQ_INT(fix16_from_str("0.0000099999"), 0);
    ASSERT_EQ_INT(fix16_from_str("0.9999999999"), 65535);
    ASSERT_EQ_INT(fix16_from_str("0.00001"), 0);
    ASSERT_EQ_INT(fix16_from_str("-0.00003"), -1);
#else
    ASSERT_EQ_INT(fix16_from_str("0.0000099999"), 1);
    ASSERT_EQ_INT(fix16_from_str("0.9999999999"), 65536);
    ASSERT_EQ_INT(fix16_from_str("0.00001"), 1);
    ASSERT_EQ_INT(fix16_from_str("-0.00003"), -2);
#endif

    const char *invalid[] = {
        "1 2", "1.0 2", "1.00000 2", "1.00000000 2", "1. 2", "1,00000000\t2",
        "-1\n0", "+1\r0", "1\v2", "1\f2", "1 \t2", "1 2 3",
        "1.0000000x", "1.0000000.0", "1,0000000,0", "1.0 x", "1e2", "NaN", "Inf", "0x10",
        ".5", "", " \t", "+", "-", "+ 1", "--1", "1.2,3", "1,2.3"
    };
    for (unsigned i = 0; i < sizeof(invalid) / sizeof(invalid[0]); i++)
        ASSERT_EQ_INT(fix16_from_str(invalid[i]), fix16_overflow);
    return 0;
}

int test_str_from_bounds()
{
    ASSERT_EQ_INT(fix16_from_str("32767.99999"), fix16_maximum);
    ASSERT_EQ_INT(fix16_from_str("-32767.99999"), -fix16_maximum);
    ASSERT_EQ_INT(fix16_from_str("-32768"), fix16_minimum);
    ASSERT_EQ_INT(fix16_from_str("-32768.000001"), fix16_minimum);
#ifdef FIXMATH_NO_ROUNDING
    ASSERT_EQ_INT(fix16_from_str("32767.999999"), fix16_maximum);
    ASSERT_EQ_INT(fix16_from_str("-32767.9999999"), -fix16_maximum);
#else
    ASSERT_EQ_INT(fix16_from_str("-32767.9999999"), fix16_minimum);
#ifndef FIXMATH_NO_OVERFLOW
    ASSERT_EQ_INT(fix16_from_str("32767.999999"), fix16_overflow);
#endif
#endif
#ifndef FIXMATH_NO_OVERFLOW
    const char *invalid[] = {
        "32768", "+32768.0", "32769", "-32769", "-32768.00002", "99999", "100000", "4294967296"
    };
    for (unsigned i = 0; i < sizeof(invalid) / sizeof(invalid[0]); i++)
        ASSERT_EQ_INT(fix16_from_str(invalid[i]), fix16_overflow);
#endif
    return 0;
}

int test_str_from_fraction()
{
    const struct
    {
        const char *str;
        fix16_t rounded, truncated;
    } cases[] = {
        {"0.0001983642578125", 13, 13},         // 13 raw units exactly
        {"-0.0001983642578125", -13, -13},
        {"0.0000152587890625", 1, 1},           // one raw unit exactly
        {"0.00000762939453125", 1, 0},          // half a raw unit exactly
        {"-0.00000762939453125", -1, 0},
        {"0.00000762939453124999", 0, 0},
        {"0.00000762939453125001", 1, 0},
        {"0.000009", 1, 0},
        {"-0.9999999999", -65536, -65535},
    };
    char buf[300];
    buf[sizeof(buf) - 1] = '\0';
    for (unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); i++)
    {
#ifdef FIXMATH_NO_ROUNDING
        fix16_t expected = cases[i].truncated;
#else
        fix16_t expected = cases[i].rounded;
#endif
        ASSERT_EQ_INT(fix16_from_str(cases[i].str), expected);
        // Trailing zeroes keep the value, however long the fraction gets
        memset(buf, '0', sizeof(buf) - 1);
        memcpy(buf, cases[i].str, strlen(cases[i].str));
        ASSERT_EQ_INT(fix16_from_str(buf), expected);
    }
    // A long nonzero tail does not reach the next raw unit
    memset(buf, '9', sizeof(buf) - 1);
    memcpy(buf, "0.0001983642578125", 18);
    ASSERT_EQ_INT(fix16_from_str(buf), 13);
    return 0;
}

int test_str_extended()
{

    fix16_t value = fix16_minimum;
    char testbuf[13];
    char goodbuf[13];

    while (value < fix16_maximum)
    {
        double fvalue = fix16_to_dbl(value);

        /* Turns out we have to jump through some hoops to round
            doubles perfectly for printing:
            http://stackoverflow.com/questions/994764/rounding-doubles-5-sprintf
            */
        fvalue = round(fvalue * 100000.) / 100000.;

        snprintf(goodbuf, 13, "%0.5f", fvalue);
        fix16_to_str(value, testbuf, 5);

        if (strcmp(goodbuf, testbuf) != 0)
        {
            printf("Value (fix16_t)%ld gave %s, should be %s\n", (long)value, testbuf,
                   goodbuf);
            return 1;
        }

        fix16_t roundtrip = fix16_from_str(testbuf);
        if (roundtrip != value)
        {
            printf("Roundtrip failed: (fix16_t)%ld -> %s -> (fix16_t)%ld\n",
                   (long)value, testbuf, (long)roundtrip);
            return 1;
        }

        value += 0x10001;
    }

    return 0;
}

int test_str_from()
{
    TEST(test_str_from_basic());
    TEST(test_str_from_leading_zeroes());
    TEST(test_str_from_syntax());
    TEST(test_str_from_bounds());
    TEST(test_str_from_fraction());
    return 0;
}

int test_str()
{
    TEST(test_str_to());
    TEST(test_str_extended());
    return 0;
}
