#include "tests_fft.h"
#include "tests.h"
#include <limits.h>

int test_fft(void)
{
#if !defined(INPUT_TYPE) && !defined(INPUT_CONVERT) && !defined(INPUT_INDEX) && !defined(OUTPUT_SCALE)
    extern void fix16_fft(uint8_t *input, fix16_t *real, fix16_t *imag, unsigned transform_length);

    // No bits to reverse at length four. Both high bytes must stay positive.
    uint8_t input[4] = {0, 128, 0, 255};
    fix16_t real[4], imag[4];
    fix16_fft(input, real, imag, 4);
    ASSERT_EQ_INT(real[0], 383L * 16384);
    ASSERT_EQ_INT(real[2], -383L * 16384);
    ASSERT_EQ_INT(imag[1], 127L * 16384);
    ASSERT_EQ_INT(imag[3], -127L * 16384);

    // Exercise both block pairs in the first butterfly stage.
    uint8_t samples[16] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};
    fix16_t r[16], i[16];
    fix16_fft(samples, r, i, 16);
    ASSERT_NEAR_DOUBLE(fix16_to_dbl(r[0]), 8.5, 0.01, "FFT DC\n");
    ASSERT_NEAR_DOUBLE(fix16_to_dbl(r[4]), -0.5, 0.01, "FFT real bin=4\n");
    ASSERT_NEAR_DOUBLE(fix16_to_dbl(i[4]), 0.5, 0.01, "FFT imaginary bin=4\n");

#if defined(TEST_FFT_LARGE) && UINT_MAX >= 65536
    // A single impulse exercises large phases without overflowing the sums.
    static uint8_t impulse[65536];
    static fix16_t re[65536], im[65536];
    impulse[1] = 255;
    fix16_fft(impulse, re, im, 65536);
    for (unsigned k = 0; k < 65536; k++)
    {
        double angle = 2 * acos(-1.0) * k / 65536;
        // At this length the normalized result in raw units is 255 * exp(-i * angle).
        ASSERT_NEAR_DOUBLE((double)re[k], 255 * cos(angle), 4.0, "FFT real bin=%u\n", k);
        ASSERT_NEAR_DOUBLE((double)im[k], -255 * sin(angle), 4.0, "FFT imaginary bin=%u\n", k);
    }
#endif
#endif
    return 0;
}
