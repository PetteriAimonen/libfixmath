/* Real-input FFT implementation using the libfixmath fix16_t datatype.
 * Not the fastest implementation ever, but has a small code size.
 *
 * Refer to http://www.dspguide.com/ch12/2.htm for information on the
 * algorithm.
 *
 * (c) 2012 Petteri Aimonen <jpa @ kapsi.fi>
 * This file is released to public domain.
 */

#ifdef __KERNEL__
#include <linux/types.h>
#else
#include <stdint.h>
#endif
#include "fix16.h"

// You can change the input datatype and intermediate scaling here.
// By default, the output is divided by the transform length to get a normalized FFT.
// Input_convert determines the scaling of intermediate values. Multiplication by 256
// gives a nice compromise between precision and numeric range.
#ifndef INPUT_TYPE
#define INPUT_TYPE uint8_t
#endif

#ifndef INPUT_CONVERT
#define INPUT_CONVERT(x) ((fix16_t)((uint32_t)(x) << 8))
#endif

#ifndef INPUT_INDEX
#define INPUT_INDEX(x) (x)
#endif

#ifndef OUTPUT_SCALE
#define OUTPUT_SCALE(transform_size)    (fix16_one * 256 / transform_size)
#endif

// Optional precomputed twiddle-table acceleration (OFF by default).
// Define FIXMATH_FFT_TWIDDLE_TABLE to precompute cos/sin once per transform
// for sizes up to 2 * FIXMATH_FFT_TWIDDLE_MAX_HALF (1024 points by default).
// When enabled, fix16_fft() can reserve up to
// 2 * FIXMATH_FFT_TWIDDLE_MAX_HALF * sizeof(fix16_t) bytes on the stack
// (4096 bytes by default); larger transforms fall back to butterfly().
#ifdef FIXMATH_FFT_TWIDDLE_TABLE
#ifndef FIXMATH_FFT_TWIDDLE_MAX_HALF
#define FIXMATH_FFT_TWIDDLE_MAX_HALF 512
#endif
#endif

// Fast calculation of DFT for a 4-point signal. Based on the simplicity
// of 4-point sinewave.
static void four_point_dft(INPUT_TYPE *input, unsigned input_stride,
                           fix16_t *real, fix16_t *imag)
{
    fix16_t x0 = INPUT_CONVERT(input[0 * input_stride]);
    fix16_t x1 = INPUT_CONVERT(input[1 * input_stride]);
    fix16_t x2 = INPUT_CONVERT(input[2 * input_stride]);
    fix16_t x3 = INPUT_CONVERT(input[3 * input_stride]);
    
    real[0] = x0 + x1 + x2 + x3;
    imag[0] = 0;
    real[1] = x0 - x2;
    imag[1] = -x1 + x3;
    real[2] = x0 - x1 + x2 - x3;
    imag[2] = 0;
    real[3] = x0 - x2;
    imag[3] = x1 - x3;
}

static inline void butterfly_step(fix16_t *rp, fix16_t *ip, unsigned blocksize,
                                  fix16_t c, fix16_t s)
{
    // Get the odd-indexed transform and multiply by sine
    fix16_t re = fix16_mul(rp[blocksize], c) - fix16_mul(ip[blocksize], s);
    fix16_t im = fix16_mul(ip[blocksize], c) + fix16_mul(rp[blocksize], s);

    // Update the transforms
    rp[blocksize] = rp[0] - re;
    ip[blocksize] = ip[0] - im;
    rp[0] += re;
    ip[0] += im;
}

// Mix N blocksize-sized transforms pairwise together to get N/2 2*blocksize-sized transforms.
static void butterfly(fix16_t *real, fix16_t *imag, unsigned blocksize, unsigned length)
{
    unsigned i, j;
    fix16_t angle = 0;
    const fix16_t angle_step = fix16_pi / blocksize;
    const unsigned angle_remainder = fix16_pi % blocksize;
    unsigned remainder = 0;

    for (i = 0; i < blocksize; i++)
    {
        fix16_t c = fix16_cos(angle);
        fix16_t s = -fix16_sin(angle);
        
        for (j = i; j < length; j += blocksize * 2)
        {
            butterfly_step(real + j, imag + j, blocksize, c, s);
        }

        // Carry the fractional step to preserve floor(pi * i / blocksize).
        angle += angle_step;
        remainder += angle_remainder;
        if (remainder >= blocksize)
        {
            remainder -= blocksize;
            angle++;
        }
    }
}

#if defined(FIXMATH_FFT_TWIDDLE_TABLE) && (FIXMATH_FFT_TWIDDLE_MAX_HALF >= 4)
// Precompute the half-transform twiddle factors once and run all butterfly stages sequentially.
static void butterfly_twiddle(fix16_t *real, fix16_t *imag, unsigned length, unsigned log_length)
{
    fix16_t tw_c[FIXMATH_FFT_TWIDDLE_MAX_HALF];
    fix16_t tw_s[FIXMATH_FFT_TWIDDLE_MAX_HALF];
    unsigned half = length >> 1;
    unsigned i;
    fix16_t angle = 0;
    const fix16_t angle_step = fix16_pi / half;
    const unsigned angle_remainder = fix16_pi % half;
    unsigned remainder = 0;

    for (i = 0; i < half; i++)
    {
        tw_c[i] = fix16_cos(angle);
        tw_s[i] = -fix16_sin(angle);

        // Carry the fractional step to preserve floor(pi * i / half).
        angle += angle_step;
        remainder += angle_remainder;
        if (remainder >= half)
        {
            remainder -= half;
            angle++;
        }
    }

    for (i = 2; i < log_length; i++)
    {
        unsigned blocksize = 1u << i;
        unsigned stride = blocksize << 1;
        unsigned tw_step = half >> i;
        unsigned bp, bi;
        for (bp = 0; bp < length; bp += stride)
        {
            unsigned tw_idx = 0;
            for (bi = 0; bi < blocksize; bi++)
            {
                butterfly_step(real + bp + bi, imag + bp + bi, blocksize,
                               tw_c[tw_idx], tw_s[tw_idx]);
                tw_idx += tw_step;
            }
        }
    }
}
#endif

// Reverse bits in a 32-bit number
static uint32_t rbit_32(uint32_t x)
{
#if defined(__GNUC__) && defined(__ARM_ARCH_7M__)
    __asm__("rbit %0,%0" : "=r"(x) : "0"(x));
    return x;
#else
    x = (((x & 0xaaaaaaaa) >> 1) | ((x & 0x55555555) << 1));
	x = (((x & 0xcccccccc) >> 2) | ((x & 0x33333333) << 2));
	x = (((x & 0xf0f0f0f0) >> 4) | ((x & 0x0f0f0f0f) << 4));
	x = (((x & 0xff00ff00) >> 8) | ((x & 0x00ff00ff) << 8));
	return((x >> 16) | (x << 16));
#endif
}

// Reverse bits in an n-bit number.
static uint32_t rbit_n(uint32_t x, unsigned n)
{
    return n ? rbit_32(x << (32 - n)) : 0;
}

// Base-2 integer logarithm
static int ilog2(unsigned x)
{
    int result = -1;
    while (x)
    {
        x >>= 1;
        result++;
    }
    return result;
}

// Compute a transform of the real-valued input array, and store results in two arrays.
// Size of each array is the same as transform_length.
// Transform length must be a power of two and at least 4.
// Intermediate sums must fit in fix16_t before output scaling.
void fix16_fft(INPUT_TYPE *input, fix16_t *real, fix16_t *imag, unsigned transform_length)
{
    int log_length = ilog2(transform_length);
    transform_length = 1u << log_length;

    unsigned i;
    for (i = 0; i < transform_length / 4; i++)
    {
        four_point_dft(input + INPUT_INDEX(rbit_n(i, log_length - 2)), transform_length / 4, real + 4*i, imag + 4*i);
    }

#if defined(FIXMATH_FFT_TWIDDLE_TABLE) && (FIXMATH_FFT_TWIDDLE_MAX_HALF >= 4)
    if ((transform_length >> 1) <= (unsigned)(FIXMATH_FFT_TWIDDLE_MAX_HALF) && log_length >= 3)
    {
        butterfly_twiddle(real, imag, transform_length, (unsigned)log_length);
    }
    else
#endif
    {
        for (i = 2; i < (unsigned) log_length; i++)
        {
            butterfly(real, imag, 1u << i, transform_length);
        }
    }
    
#ifdef OUTPUT_SCALE
    fix16_t scale = OUTPUT_SCALE(transform_length);
    for (i = 0; i < transform_length; i++)
    {
        real[i] = fix16_mul(real[i], scale);
        imag[i] = fix16_mul(imag[i], scale);
    }
#endif
}

/* Just some test code
#include <stdio.h>
int main()
{
    INPUT_TYPE input[16] = {1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16};
    fix16_t real[16], imag[16];
    
    fix16_fft(input, real, imag, 16);
    
    int count = 16;
    int i;
    for (i = 0; i < count; i++)
    {
        printf("%d: %0.4f, %0.4f\n", i, fix16_to_float(real[i]), fix16_to_float(imag[i]));
    }
    return 0;
}
*/
