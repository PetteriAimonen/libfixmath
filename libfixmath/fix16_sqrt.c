#include "fix16.h"
#include "fix16_clz.h"

#if !defined(FIXMATH_NO_64BIT) && !defined(FIXMATH_NO_HARD_DIVISION) && defined(UINTPTR_MAX) && (UINTPTR_MAX > 0xFFFFFFFFu)
/* 192-entry initial-guess table: min(255, round(sqrt((i + 64.5) * 256))) for i in [0, 191].
 * Gives >7 bits of initial accuracy so two integer Newton-Raphson iterations
 * converge to within +1 of floor(sqrt(num << 16)) over the full Q16.16 range.
 */
static const uint8_t _fix16_sqrt_lut[192] = {
    128, 129, 130, 131, 132, 133, 134, 135, 136, 137, 138, 139, 140, 141, 142, 143,
    144, 144, 145, 146, 147, 148, 149, 150, 151, 151, 152, 153, 154, 155, 156, 156,
    157, 158, 159, 160, 160, 161, 162, 163, 164, 164, 165, 166, 167, 167, 168, 169,
    170, 170, 171, 172, 173, 173, 174, 175, 176, 176, 177, 178, 179, 179, 180, 181,
    181, 182, 183, 183, 184, 185, 186, 186, 187, 188, 188, 189, 190, 190, 191, 192,
    192, 193, 194, 194, 195, 196, 196, 197, 198, 198, 199, 200, 200, 201, 201, 202,
    203, 203, 204, 205, 205, 206, 206, 207, 208, 208, 209, 210, 210, 211, 211, 212,
    213, 213, 214, 214, 215, 216, 216, 217, 217, 218, 219, 219, 220, 220, 221, 221,
    222, 223, 223, 224, 224, 225, 225, 226, 227, 227, 228, 228, 229, 229, 230, 230,
    231, 232, 232, 233, 233, 234, 234, 235, 235, 236, 237, 237, 238, 238, 239, 239,
    240, 240, 241, 241, 242, 242, 243, 243, 244, 244, 245, 246, 246, 247, 247, 248,
    248, 249, 249, 250, 250, 251, 251, 252, 252, 253, 253, 254, 254, 255, 255, 255
};

fix16_t fix16_sqrt(fix16_t inValue)
{
    if (inValue == 0)
        return 0;

    uint8_t neg  = (inValue < 0);
    uint32_t num = fix_abs(inValue);
    uint64_t x64 = (uint64_t)num << 16;

    unsigned lz   = fix16_clz32(num);
    unsigned pair = (47u - lz) >> 1; /* 8..23 */
    unsigned idx  = (unsigned)(x64 >> (2u * pair - 6u)) - 64u; /* 0..191 */

    uint64_t r = (uint64_t)_fix16_sqrt_lut[idx] << (pair - 7u);
    r = (r + x64 / r) >> 1;
    r = (r + x64 / r) >> 1;
    if (r * r > x64)
        r--;

#ifndef FIXMATH_NO_ROUNDING
    if (x64 - r * r > r)
        r++;
#endif

    return (neg ? -(fix16_t)r : (fix16_t)r);
}
#else
/* The square root algorithm is quite directly from
 * http://en.wikipedia.org/wiki/Methods_of_computing_square_roots#Binary_numeral_system_.28base_2.29
 * An important difference is that it is split to two parts
 * in order to use only 32-bit operations.
 *
 * Note that for negative numbers we return -sqrt(-inValue).
 * Not sure if someone relies on this behaviour, but not going
 * to break it for now. It doesn't slow the code much overall.
 */
fix16_t fix16_sqrt(fix16_t inValue)
{
    uint8_t neg     = (inValue < 0);
    uint32_t num    = fix_abs(inValue);
    uint32_t result = 0;
    uint32_t bit;
    uint8_t n;

#if !defined(__AVR__) && !defined(FIXMATH_OPTIMIZE_8BIT) && !defined(FIXMATH_NO_HARD_DIVISION)
    if (inValue == 0)
        return 0;

    bit = (uint32_t)1 << ((31u - fix16_clz32(num)) & ~1u);
#else
    // Many numbers will be less than 15, so
    // this gives a good balance between time spent
    // in if vs. time spent in the while loop
    // when searching for the starting value.
    if (num & 0xFFF00000UL)
        bit = (uint32_t)1 << 30;
    else
        bit = (uint32_t)1 << 18;

    while (bit > num)
        bit >>= 2;
#endif

    // The main part is executed twice, in order to avoid
    // using 64 bit values in computations.
    for (n = 0; n < 2; n++)
    {
        // First we get the top 24 bits of the answer.
        while (bit)
        {
            if (num >= result + bit)
            {
                num -= result + bit;
                result = (result >> 1) + bit;
            }
            else
            {
                result = (result >> 1);
            }
            bit >>= 2;
        }

        if (n == 0)
        {
            // Then process it again to get the lowest 8 bits.
            if (num > 65535u)
            {
                // The remainder 'num' is too large to be shifted left
                // by 16, so we have to add 0.5 to result manually and
                // adjust 'num' accordingly.
                // num = a - (result + 0.5)^2
                //     = num + result^2 - (result + 0.5)^2
                //     = num - result - 0.25
                num -= result;
                num    = (num << 16) - 0x4000u;
                result = (result << 16) + 0x8000u;
            }
            else
            {
                num <<= 16;
                result <<= 16;
            }

            bit = (uint32_t)1 << 14;
        }
    }

#ifndef FIXMATH_NO_ROUNDING
    // Finally, if next bit would have been 1, round the result upwards.
    if (num > result)
    {
        result++;
    }
#endif

    return (neg ? -(fix16_t)result : (fix16_t)result);
}
#endif
