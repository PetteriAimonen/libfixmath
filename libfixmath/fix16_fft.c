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
#define INPUT_CONVERT(x) ((x) << 8)
#endif

#ifndef INPUT_INDEX
#define INPUT_INDEX(x) (x)
#endif

#ifndef OUTPUT_SCALE
#define OUTPUT_SCALE(transform_size)    (fix16_one * 256 / transform_size)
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

#if !defined(FIXMATH_NO_64BIT) && !defined(FIXMATH_OPTIMIZE_8BIT)
static inline fix16_t _fix16_fft_mul(fix16_t a, fix16_t b)
{
    int64_t product = (int64_t)a * b;
#if !defined(FIXMATH_NO_OVERFLOW) || !defined(FIXMATH_NO_ROUNDING)
    int64_t neg = (product < 0) ? -1 : 0;
#endif
#ifndef FIXMATH_NO_OVERFLOW
    if ((product >> 47) != neg)
        return fix16_overflow;
#endif
#ifdef FIXMATH_NO_ROUNDING
    return (fix16_t)(product >> 16);
#else
    product += neg;
    return (fix16_t)((product >> 16) + ((product & 0x8000) >> 15));
#endif
}
#else
#define _fix16_fft_mul(a, b) fix16_mul((a), (b))
#endif

// Mix N blocksize-sized transforms pairwise together to get N/2 2*blocksize-sized transforms.
static void butterfly(fix16_t *real, fix16_t *imag, unsigned blocksize, unsigned blockpairs)
{
    unsigned i, j;
    for (i = 0; i < blocksize; i++)
    {
        fix16_t angle = fix16_pi * i / blocksize;
        fix16_t c = fix16_cos(angle);
        fix16_t s = -fix16_sin(angle);
        
        fix16_t *rp = real + i;
        fix16_t *ip = imag + i;
        for (j = 0; j < blockpairs; j++)
        {
            // Get the odd-indexed tranform and multiply by sine
            fix16_t re = _fix16_fft_mul(rp[blocksize], c) - _fix16_fft_mul(ip[blocksize], s);
            fix16_t im = _fix16_fft_mul(ip[blocksize], c) + _fix16_fft_mul(rp[blocksize], s);
            
            // Update the transforms
            rp[blocksize] = rp[0] - re;
            ip[blocksize] = ip[0] - im;
            rp[0] += re;
            ip[0] += im;
            
            rp += blocksize * 2;
            ip += blocksize * 2;
        }
    }
}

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
    return rbit_32(x << (32 - n));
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
// Transform length must be a power of two and atleast 4.
void fix16_fft(INPUT_TYPE *input, fix16_t *real, fix16_t *imag, unsigned transform_length)
{
    int log_length = ilog2(transform_length);
    transform_length = 1 << log_length;

    unsigned i;
    for (i = 0; i < transform_length / 4; i++)
    {
        four_point_dft(input + INPUT_INDEX(rbit_n(i, log_length - 2)), transform_length / 4, real + 4*i, imag + 4*i);
    }

#ifndef FIXMATH_FFT_NO_TWIDDLE_TABLE
    unsigned half = transform_length >> 1;
    if (half <= 512 && log_length >= 3)
    {
        fix16_t tw_c[512];
        fix16_t tw_s[512];
        unsigned half_shift = (unsigned)(log_length - 1);
        for (i = 0; i < half; i++)
        {
            fix16_t angle = (fix16_t)(((uint32_t)fix16_pi * i) >> half_shift);
            tw_c[i] = fix16_cos(angle);
            tw_s[i] = -fix16_sin(angle);
        }

        for (i = 2; i < (unsigned)log_length; i++)
        {
            unsigned blocksize = 1u << i;
            unsigned stride = blocksize << 1;
            unsigned blockpairs = transform_length / stride;
            unsigned tw_step = half / blocksize;
            unsigned bp, bi;
            for (bp = 0; bp < blockpairs; bp++)
            {
                fix16_t *re_lo = real + bp * stride;
                fix16_t *re_hi = re_lo + blocksize;
                fix16_t *im_lo = imag + bp * stride;
                fix16_t *im_hi = im_lo + blocksize;
                for (bi = 0; bi < blocksize; bi++)
                {
                    fix16_t c = tw_c[bi * tw_step];
                    fix16_t s = tw_s[bi * tw_step];
                    fix16_t ro = re_hi[bi];
                    fix16_t io = im_hi[bi];
                    fix16_t re = _fix16_fft_mul(ro, c) - _fix16_fft_mul(io, s);
                    fix16_t im = _fix16_fft_mul(io, c) + _fix16_fft_mul(ro, s);
                    fix16_t r0 = re_lo[bi];
                    fix16_t i0 = im_lo[bi];
                    re_hi[bi] = r0 - re;
                    im_hi[bi] = i0 - im;
                    re_lo[bi] = r0 + re;
                    im_lo[bi] = i0 + im;
                }
            }
        }
    }
    else
#endif
    {
        for (i = 2; i < (unsigned) log_length; i++)
        {
            butterfly(real, imag, 1 << i, transform_length / (2 << i));
        }
    }
    
#ifdef OUTPUT_SCALE
    fix16_t scale = OUTPUT_SCALE(transform_length);
    for (i = 0; i < transform_length; i++)
    {
        real[i] = _fix16_fft_mul(real[i], scale);
        imag[i] = _fix16_fft_mul(imag[i], scale);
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
