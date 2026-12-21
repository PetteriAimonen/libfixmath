#include "fix16.h"
#ifdef __KERNEL__
#include <linux/types.h>
#define uint_fast8_t uint8_t
#else
#include <stdbool.h>
#endif


#ifndef FIXMATH_NO_CACHE
static fix16_t _fix16_exp_cache_index[4096]  = { 0 };
static fix16_t _fix16_exp_cache_value[4096]  = { 0 };
#endif



#ifdef __GNUC__
static inline unsigned _fix16_exp_clz(uint32_t x)
{
	return (unsigned)__builtin_clz(x);
}
#else
static unsigned _fix16_exp_clz(uint32_t x)
{
	unsigned n = 0;
	if (!(x & 0xFFFF0000u)) { n += 16; x <<= 16; }
	if (!(x & 0xFF000000u)) { n += 8;  x <<= 8;  }
	if (!(x & 0xF0000000u)) { n += 4;  x <<= 4;  }
	if (!(x & 0xC0000000u)) { n += 2;  x <<= 2;  }
	if (!(x & 0x80000000u)) { n += 1; }
	return n;
}
#endif

#ifndef FIXMATH_NO_64BIT
/* Zero-division unrolled positive Q16.16 exponential for 0 <= mag <= 681390.
 * Computes the exact same Q28 range reduction and Taylor sum as the loop
 * implementation, using Barrett multiply-shift in place of runtime divisions.
 */
static fix16_t _fix16_exp_pos(uint32_t mag)
{
	const uint64_t ln2 = 186065279ULL;
	uint64_t k = ((uint64_t)mag * 6196328019ULL) >> 48;
	uint64_t rem = ((uint64_t)mag << 12) - k * ln2;
	unsigned shift = (unsigned)(14u - k);

	uint64_t term = rem;
	uint64_t sum = (1ULL << 28) + term;
	uint64_t p1, p2;

#ifdef FIXMATH_NO_ROUNDING
	#define _EXP_RADD 0ULL
	#define _EXP_R(n) 0ULL
#else
	#define _EXP_RADD 0x8000ULL
	#define _EXP_R(n) ((uint64_t)((n) / 2))
#endif

	// i = 2
	p1 = ((term >> 12) * rem + _EXP_RADD) >> 16;
	p2 = (((term & 0xFFFULL) * rem + _EXP_RADD) >> 16) >> 12;
	term = (p1 + p2 + _EXP_R(2)) >> 1;
	sum += term;

	// i = 3
	p1 = ((term >> 12) * rem + _EXP_RADD) >> 16;
	p2 = (((term & 0xFFFULL) * rem + _EXP_RADD) >> 16) >> 12;
	term = ((p1 + p2 + _EXP_R(3)) * 1431655766ULL) >> 32;
	sum += term;

	// i = 4
	p1 = ((term >> 12) * rem + _EXP_RADD) >> 16;
	p2 = (((term & 0xFFFULL) * rem + _EXP_RADD) >> 16) >> 12;
	term = (p1 + p2 + _EXP_R(4)) >> 2;
	sum += term;

	// i = 5
	p1 = ((term >> 12) * rem + _EXP_RADD) >> 16;
	p2 = (((term & 0xFFFULL) * rem + _EXP_RADD) >> 16) >> 12;
	term = ((p1 + p2 + _EXP_R(5)) * 858993460ULL) >> 32;
	sum += term;

	// i = 6
	p1 = ((term >> 12) * rem + _EXP_RADD) >> 16;
	p2 = (((term & 0xFFFULL) * rem + _EXP_RADD) >> 16) >> 12;
	term = ((p1 + p2 + _EXP_R(6)) * 715827883ULL) >> 32;
	sum += term;

	// i = 7
	p1 = ((term >> 12) * rem + _EXP_RADD) >> 16;
	p2 = (((term & 0xFFFULL) * rem + _EXP_RADD) >> 16) >> 12;
	term = ((p1 + p2 + _EXP_R(7)) * 613566757ULL) >> 32;
	sum += term;

	// i = 8, 9, 10: term < 4096 so (term >> 12) == 0 always.
	p2 = (term * rem + _EXP_RADD) >> 28;
	term = (p2 + _EXP_R(8)) >> 3;
	sum += term;

	p2 = (term * rem + _EXP_RADD) >> 28;
	term = ((p2 + _EXP_R(9)) * 477218589ULL) >> 32;
	sum += term;

	p2 = (term * rem + _EXP_RADD) >> 28;
	term = ((p2 + _EXP_R(10)) * 429496730ULL) >> 32;
	sum += term;

	#undef _EXP_RADD
	#undef _EXP_R

	uint64_t s2 = sum << 2;
#ifndef FIXMATH_NO_ROUNDING
	s2 += (1ULL << shift) >> 1;
#endif
	return (fix16_t)(s2 >> shift);
}
#endif

fix16_t fix16_exp(fix16_t inValue) {
	if(inValue == 0        ) return fix16_one;
	if(inValue == fix16_one) return fix16_e;
	if(inValue >= 681391   ) return fix16_maximum;
	if(inValue <= -772243  ) return 0;

	// Use exp(x) = exp(x/2)^2 to avoid overflow in the reciprocal calculation.
	if (inValue < -fix16_from_int(10))
	{
		fix16_t half = fix16_exp(inValue / 2);
		return fix16_mul(half, half);
	}

	#ifndef FIXMATH_NO_CACHE
    fix16_t tempIndex = (inValue ^ (inValue >> 4)) & 0x0FFF;
	if(_fix16_exp_cache_index[tempIndex] == inValue)
		return _fix16_exp_cache_value[tempIndex];
	#endif

	// The power-series converges much faster on positive values
	// and exp(-x) = 1/exp(x).
	bool neg = (inValue < 0);
	if (neg) inValue = -inValue;

#ifndef FIXMATH_NO_64BIT
	fix16_t result = _fix16_exp_pos((uint32_t)inValue);
#else
	// Reduce x = k*ln(2) + r in Q28 so that r keeps its precision through
	// the final 2^k scaling. The input limits give k <= 14.
	const uint32_t ln2 = 186065279;
	uint32_t remainder = (uint32_t)inValue << 12;
	uint_fast8_t shift = 14;
	while (remainder >= ln2)
	{
		remainder -= ln2;
		shift--;
	}

	// Sum the series of exp(r) in Q28. The terms vanish by r^11/11! since
	// r < ln(2). Each Q28 product takes two fix16_mul calls on the high and
	// low bits of the term, neither of which can overflow.
	fix16_t term = remainder;
	uint32_t sum = ((uint32_t)1 << 28) + term;
	uint_fast8_t i;
	for (i = 2; term != 0; i++)
	{
		term = fix16_mul(term >> 12, remainder)
			+ (fix16_mul(term & 0xFFF, remainder) >> 12);
		#ifndef FIXMATH_NO_ROUNDING
		term += i / 2;
		#endif
		term /= i;
		sum += term;
	}

	// Scale by 2^k to Q16. The 681391 limit keeps the result below 2^31.
	// Positive results are within 82 raw units (64 without rounding).
	sum <<= 2;
	#ifndef FIXMATH_NO_ROUNDING
	sum += ((uint32_t)1 << shift) >> 1;
	#endif
	fix16_t result = sum >> shift;
#endif

	if (neg) result = fix16_div(fix16_one, result);

	#ifndef FIXMATH_NO_CACHE
	_fix16_exp_cache_index[tempIndex] = neg ? -inValue : inValue;
	_fix16_exp_cache_value[tempIndex] = result;
	#endif

	return result;
}



fix16_t fix16_log(fix16_t inValue)
{
	fix16_t guess = fix16_from_int(2);
	fix16_t delta;
	fix16_t scaling = 0;
	int count = 0;
	
	if (inValue <= 0)
		return fix16_minimum;
	
	// Bring the value to the most accurate range (1 < x < 100)
	const fix16_t e_to_fourth = 3578144;
	while (inValue > fix16_from_int(100))
	{
		inValue = fix16_div(inValue, e_to_fourth);
		scaling += fix16_from_int(4);
	}
	
	if (inValue < fix16_one)
	{
		// Powers of two normalize exactly; multiplying tiny inputs by e^4 loses precision.
		unsigned s = _fix16_exp_clz((uint32_t)inValue) - 15u;
		inValue <<= s;
		scaling -= (fix16_t)s * 45426; // ln(2) in Q16; at most 16 shifts accumulate <1.5 raw units.
	}

	// Iteration 0: fix16_exp(fix16_from_int(2)) == 484249 in both rounded and unrounded modes.
	{
		const fix16_t exp_2 = 484249;
		delta = fix16_div(inValue - exp_2, exp_2);
		if (delta > fix16_from_int(3))
			delta = fix16_from_int(3);
		guess += delta;
		count = 1;
	}

	while ((count < 11) && ((delta > 1) || (delta < -1)))
	{
		// Solving e(x) = y using Newton's method
		// f(x) = e(x) - y
		// f'(x) = e(x)
		fix16_t e;
#ifndef FIXMATH_NO_64BIT
		if (guess == 0)
			e = fix16_one;
		else if (guess > 0 && guess < 681391)
			e = _fix16_exp_pos((uint32_t)guess);
		else
			e = fix16_exp(guess);
#else
		e = fix16_exp(guess);
#endif
		delta = fix16_div(inValue - e, e);

		// It's unlikely that logarithm is very large, so avoid overshooting.
		if (delta > fix16_from_int(3))
			delta = fix16_from_int(3);

		guess += delta;
		count++;
	}
	
	return guess + scaling;
}



static inline fix16_t fix16_rs(fix16_t x)
{
	#ifdef FIXMATH_NO_ROUNDING
		return (x >> 1);
	#else
		fix16_t y = (x >> 1) + (x & 1);
		return y;
	#endif
}

/**
 * This assumes that the input value is >= 1.
 * 
 * Note that this is only ever called with inValue >= 1 (because it has a wrapper to check. 
 * As such, the result is always less than the input. 
 */
static fix16_t fix16__log2_inner(fix16_t x)
{
	fix16_t result = 0;
	
	while(x >= fix16_from_int(2))
	{
		result++;
		x = fix16_rs(x);
	}

	if(x == 0) return (result << 16);

	uint_fast8_t i;
#ifndef FIXMATH_NO_64BIT
	uint64_t xv = (uint64_t)(uint32_t)x;
	for(i = 16; i > 0; i--)
	{
		#ifdef FIXMATH_NO_ROUNDING
		uint64_t sq = (xv * xv) >> 16;
		#else
		uint64_t sq = (xv * xv + 0x8000ULL) >> 16;
		#endif
		int ge = (sq >= (uint64_t)fix16_from_int(2));
		result = (result << 1) | ge;
		#ifdef FIXMATH_NO_ROUNDING
		xv = ge ? (sq >> 1) : sq;
		#else
		xv = ge ? ((sq >> 1) + (sq & 1u)) : sq;
		#endif
	}
	#ifndef FIXMATH_NO_ROUNDING
		if(((xv * xv + 0x8000ULL) >> 16) >= (uint64_t)fix16_from_int(2))
			result++;
	#endif
#else
	for(i = 16; i > 0; i--)
	{
		x = fix16_mul(x, x);
		result <<= 1;
		if(x >= fix16_from_int(2))
		{
			result |= 1;
			x = fix16_rs(x);
		}
	}
	#ifndef FIXMATH_NO_ROUNDING
		x = fix16_mul(x, x);
		if(x >= fix16_from_int(2)) result++;
	#endif
#endif
	
	return result;
}



/**
 * calculates the log base 2 of input.
 * Note that negative inputs are invalid! (will return fix16_overflow, since there are no exceptions)
 * 
 * i.e. 2 to the power output = input.
 * It's equivalent to the log or ln functions, except it uses base 2 instead of base 10 or base e.
 * This is useful as binary things like this are easy for binary devices, like modern microprocessros, to calculate.
 * 
 * This can be used as a helper function to calculate powers with non-integer powers and/or bases.
 */
fix16_t fix16_log2(fix16_t x)
{
	// Note that a negative x gives a non-real result.
	// If x == 0, the limit of log2(x)  as x -> 0 = -infinity.
	// log2(-ve) gives a complex result.
	if (x <= 0) return fix16_overflow;

	// Normalize small inputs without forming an overflowing reciprocal.
	if (x < fix16_one)
	{
		unsigned s = _fix16_exp_clz((uint32_t)x) - 15u;
		x <<= s;
		return fix16__log2_inner(x) - (fix16_t)s * fix16_one;
	}

	// If input >= 1, just proceed as normal.
	// Note that x == fix16_one is a special case, where the answer is 0.
	return fix16__log2_inner(x);
}

/**
 * This is a wrapper for fix16_log2 which implements saturation arithmetic.
 */
fix16_t fix16_slog2(fix16_t x)
{
	fix16_t retval = fix16_log2(x);
	// The only overflow possible is when the input is negative.
	if(retval == fix16_overflow)
		return fix16_minimum;
	return retval;
}
