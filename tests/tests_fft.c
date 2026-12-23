#include "tests_fft.h"
#include "tests.h"
#include <limits.h>
#include <string.h>

#if !defined(INPUT_TYPE) && !defined(INPUT_CONVERT) && !defined(INPUT_INDEX) && !defined(OUTPUT_SCALE)
extern void fix16_fft(uint8_t *input, fix16_t *real, fix16_t *imag, unsigned transform_length);

#if UINT_MAX >= 65536
#define FFT_TEST_MAX_N 2048u

static uint8_t fft_input[FFT_TEST_MAX_N];
static fix16_t fft_real[FFT_TEST_MAX_N];
static fix16_t fft_imag[FFT_TEST_MAX_N];

static void dft_ref_bin(const uint8_t *input, unsigned n, unsigned k, double *out_re, double *out_im)
{
    const double two_pi = 2.0 * acos(-1.0);
    double re = 0.0;
    double im = 0.0;
    for (unsigned idx = 0; idx < n; idx++)
    {
        double angle = two_pi * (double)k * (double)idx / (double)n;
        double sample = (double)input[idx];
        re += sample * cos(angle);
        im -= sample * sin(angle);
    }
    *out_re = re / (double)n;
    *out_im = im / (double)n;
}

static int test_fft_dc(unsigned n)
{
    const uint8_t level = 200;
    for (unsigned i = 0; i < n; i++)
        fft_input[i] = level;

    fix16_fft(fft_input, fft_real, fft_imag, n);

#ifdef FIXMATH_FAST_SIN
    // FIXMATH_FAST_SIN approximates cos(0) with ~0.12% error, which accumulates across log2(N)-2 stages.
    ASSERT_NEAR_DOUBLE((double)level, fix16_to_dbl(fft_real[0]), 2.5,
                       "DC real[0] N=%u\n", n);
    ASSERT_NEAR_DOUBLE(0.0, fix16_to_dbl(fft_imag[0]), 0.1,
                       "DC imag[0] N=%u\n", n);
    for (unsigned k = 1; k < n; k++)
    {
        ASSERT_NEAR_DOUBLE(0.0, fix16_to_dbl(fft_real[k]), 2.5,
                           "DC real[%u] N=%u\n", k, n);
        ASSERT_NEAR_DOUBLE(0.0, fix16_to_dbl(fft_imag[k]), 0.5,
                           "DC imag[%u] N=%u\n", k, n);
    }
#else
    ASSERT_EQ_INT(fft_real[0], fix16_from_int(level));
    ASSERT_EQ_INT(fft_imag[0], 0);
    for (unsigned k = 1; k < n; k++)
    {
        ASSERT_EQ_INT(fft_real[k], 0);
        ASSERT_EQ_INT(fft_imag[k], 0);
    }
#endif
    return 0;
}

static int test_fft_impulse(unsigned n)
{
    const double two_pi = 2.0 * acos(-1.0);

    // Zero-lag impulse: flat real spectrum 255 / N, zero imaginary part.
    memset(fft_input, 0, n);
    fft_input[0] = 255;
    fix16_fft(fft_input, fft_real, fft_imag, n);
    double expected_dc = 255.0 / (double)n;
    for (unsigned k = 0; k < n; k++)
    {
#ifdef FIXMATH_FAST_SIN
        ASSERT_NEAR_DOUBLE(expected_dc, fix16_to_dbl(fft_real[k]), 0.5,
                           "impulse(0) real N=%u k=%u\n", n, k);
        ASSERT_NEAR_DOUBLE(0.0, fix16_to_dbl(fft_imag[k]), 0.05,
                           "impulse(0) imag N=%u k=%u\n", n, k);
#else
        ASSERT_NEAR_DOUBLE(expected_dc, fix16_to_dbl(fft_real[k]), 0.002,
                           "impulse(0) real N=%u k=%u\n", n, k);
        ASSERT_EQ_INT(fft_imag[k], 0);
#endif
    }

    // Unit-delayed impulse: exercises every twiddle factor exp(-j * 2*pi*k/N).
    memset(fft_input, 0, n);
    fft_input[1] = 200;
    fix16_fft(fft_input, fft_real, fft_imag, n);
#ifdef FIXMATH_FAST_SIN
    const double tol = 0.5;
#else
    const double tol = 0.01;
#endif
    for (unsigned k = 0; k < n; k++)
    {
        double angle = two_pi * (double)k / (double)n;
        double ref_re = (200.0 / (double)n) * cos(angle);
        double ref_im = -(200.0 / (double)n) * sin(angle);
        ASSERT_NEAR_DOUBLE(ref_re, fix16_to_dbl(fft_real[k]), tol,
                           "impulse(1) real N=%u k=%u\n", n, k);
        ASSERT_NEAR_DOUBLE(ref_im, fix16_to_dbl(fft_imag[k]), tol,
                           "impulse(1) imag N=%u k=%u\n", n, k);
    }
    return 0;
}

static int test_fft_general(unsigned n)
{
    uint32_t state = 0x12345678u ^ n;
    double time_energy = 0.0;
    for (unsigned i = 0; i < n; i++)
    {
        state = state * 1103515245u + 12345u;
        fft_input[i] = (uint8_t)((state >> 16) & 0xFFu);
        double s = (double)fft_input[i];
        time_energy += s * s;
    }
    time_energy /= (double)n;

    fix16_fft(fft_input, fft_real, fft_imag, n);

#ifdef FIXMATH_FAST_SIN
    const double bin_tol = 2.0;
    const double sym_tol = 1.0;
    const double energy_rel = 0.02;
#else
    const double bin_tol = 0.05;
    const double sym_tol = 0.05;
    const double energy_rel = 0.002;
#endif

    // Check reference DFT on every bin for N <= 256, and strided bins for larger N.
    unsigned step = (n <= 256) ? 1u : (n / 32u);
    for (unsigned k = 0; k < n; k += step)
    {
        double ref_re, ref_im;
        dft_ref_bin(fft_input, n, k, &ref_re, &ref_im);
        ASSERT_NEAR_DOUBLE(ref_re, fix16_to_dbl(fft_real[k]), bin_tol,
                           "general real N=%u k=%u\n", n, k);
        ASSERT_NEAR_DOUBLE(ref_im, fix16_to_dbl(fft_imag[k]), bin_tol,
                           "general imag N=%u k=%u\n", n, k);
    }

    // Real-input FFT must satisfy conjugate symmetry and Parseval's identity.
    ASSERT_NEAR_DOUBLE(0.0, fix16_to_dbl(fft_imag[0]), sym_tol, "general imag[0] N=%u\n", n);
    ASSERT_NEAR_DOUBLE(0.0, fix16_to_dbl(fft_imag[n / 2]), sym_tol, "general imag[N/2] N=%u\n", n);
    for (unsigned k = 1; k < n / 2; k++)
    {
        ASSERT_NEAR_DOUBLE(fix16_to_dbl(fft_real[k]), fix16_to_dbl(fft_real[n - k]), sym_tol,
                           "Hermitian real N=%u k=%u\n", n, k);
        ASSERT_NEAR_DOUBLE(fix16_to_dbl(fft_imag[k]), -fix16_to_dbl(fft_imag[n - k]), sym_tol,
                           "Hermitian imag N=%u k=%u\n", n, k);
    }

    double freq_energy = 0.0;
    for (unsigned k = 0; k < n; k++)
    {
        double re = fix16_to_dbl(fft_real[k]);
        double im = fix16_to_dbl(fft_imag[k]);
        freq_energy += re * re + im * im;
    }
    ASSERT_NEAR_DOUBLE(time_energy, freq_energy, time_energy * energy_rel + 0.5,
                       "Parseval energy N=%u\n", n);
    return 0;
}

static int test_fft_sizes(void)
{
    static const unsigned sizes[] = {4, 8, 16, 32, 64, 256, 1024, 2048};
    for (size_t i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++)
    {
        unsigned n = sizes[i];
        if (test_fft_dc(n))
            return 1;
        if (test_fft_impulse(n))
            return 1;
        if (test_fft_general(n))
            return 1;
    }
    return 0;
}
#endif
#endif

int test_fft(void)
{
#if !defined(INPUT_TYPE) && !defined(INPUT_CONVERT) && !defined(INPUT_INDEX) && !defined(OUTPUT_SCALE)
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

#if UINT_MAX >= 65536
    TEST(test_fft_sizes());
#endif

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
