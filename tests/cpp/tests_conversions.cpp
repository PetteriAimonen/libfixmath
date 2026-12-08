#include <libfixmath/fix16.hpp>

#define CHECK(condition) do { if (!(condition)) return __LINE__; } while (0)

int main(void)
{
    const fix16_t inputs[] = {0x7FFF7FFFL, fix16_minimum, 0x00008000L, -0x00008000L, 0x00007FFFL, -0x00007FFFL};
#ifndef FIXMATH_NO_ROUNDING
    const int16_t expected[] = {32767, -32768, 1, -1, 0, 0};
#else
    const int16_t expected[] = {32767, -32768, 0, -1, 0, -1};
#endif
    for (unsigned i = 0; i < sizeof(inputs) / sizeof(inputs[0]); i++)
    {
        const Fix16 value(inputs[i]);
        CHECK(static_cast<fix16_t>(value) == inputs[i]);
        CHECK(static_cast<int16_t>(value) == expected[i]);
    }
    // From 32767.5 rounding gives 32768; int16_t saturates to 32767, unchecked with FIXMATH_NO_OVERFLOW.
#if defined(FIXMATH_NO_ROUNDING) || !defined(FIXMATH_NO_OVERFLOW)
    CHECK(static_cast<int16_t>(Fix16(fix16_maximum)) == 32767);
    CHECK(static_cast<int16_t>(Fix16(fix16_t(0x7FFF8000L))) == 32767);
#endif

    const Fix16 raw(fix16_t(1));
    const Fix16 whole(int16_t(1));
    CHECK(raw.value == 1);
    CHECK(whole.value == fix16_one);
    Fix16 assigned;
    assigned = fix16_t(1);
    CHECK(assigned.value == raw.value);
    assigned = int16_t(1);
    CHECK(assigned.value == whole.value);
    CHECK((raw + fix16_t(1)).value == 2);
    CHECK((raw + int16_t(1)).value == fix16_one + 1);
    CHECK(raw == fix16_t(1));
    CHECK(whole == int16_t(1));

    // Floating comparisons quantize the operand before comparing raw values.
    const Fix16 zero;
    const float fraction = 0.25f / 65536.0f;
    CHECK(zero == fraction);
    CHECK(!(zero != fraction));
    CHECK(zero <= fraction);
    CHECK(zero >= fraction);
    CHECK(!(zero < fraction));
    CHECK(!(zero > fraction));
    CHECK(zero == -fraction);
    CHECK(zero == 0.25 / 65536.0);
    CHECK(zero == -0.25 / 65536.0);
    CHECK(Fix16(fraction).value == 0);
    assigned = fraction;
    CHECK(assigned.value == 0);
    CHECK((raw + fraction).value == 1);
    CHECK(Fix16(0.25 / 65536.0).value == 0);
    assigned = 0.25 / 65536.0;
    CHECK(assigned.value == 0);
    CHECK((raw + 0.25 / 65536.0).value == 1);

    CHECK(Fix16(128.0000152587890625f).value == 8388609L);
    CHECK(Fix16(-128.0000152587890625f).value == -8388609L);
    CHECK(Fix16(0.4999999701976776123046875f / 65536.0f).value == 0);
    CHECK(Fix16(-0.4999999701976776123046875f / 65536.0f).value == 0);
#ifndef FIXMATH_NO_ROUNDING
    CHECK(Fix16(0.5f / 65536.0f).value == 1);
    CHECK(Fix16(-0.5f / 65536.0f).value == -1);
    CHECK(raw == 0.5f / 65536.0f);
#else
    CHECK(Fix16(0.5f / 65536.0f).value == 0);
    CHECK(Fix16(-0.5f / 65536.0f).value == 0);
    CHECK(zero == 0.5f / 65536.0f);
#endif
    // The existing double conversion always rounds, independently of the flag.
    CHECK(Fix16(0.5 / 65536.0).value == 1);
    CHECK(Fix16(-0.5 / 65536.0).value == -1);
    CHECK(raw == 0.5 / 65536.0);
    return 0;
}
