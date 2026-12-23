#ifdef __KERNEL__
#ifndef CHAR_BIT
#define CHAR_BIT 8	/* Normally in <limits.h> */
#endif
#else
#include <limits.h>
#endif
#include "fix16.h"

#if defined(FIXMATH_SIN_LUT)
#include "fix16_trig_sin_lut.h"
#elif !defined(FIXMATH_NO_CACHE)
static fix16_t _fix16_sin_cache_index[4096]  = { 0 };
static fix16_t _fix16_sin_cache_value[4096]  = { 0 };
#endif

#ifndef FIXMATH_NO_CACHE
static fix16_t _fix16_atan_cache_index[2][4096] = { { 0 }, { 0 } };
static fix16_t _fix16_atan_cache_value[4096] = { 0 };
#endif


#if !defined(FIXMATH_NO_64BIT) && !defined(FIXMATH_OPTIMIZE_8BIT)
static inline int32_t _fix16_div256_trunc_i32(int32_t x)
{
	uint32_t ax = (x < 0) ? (0u - (uint32_t)x) : (uint32_t)x;
	uint32_t q  = ax >> 8;
	return (x < 0) ? (int32_t)(0u - q) : (int32_t)q;
}

static inline fix16_t _fix16_trig_mul_no_ovf(fix16_t a, fix16_t b)
{
	int64_t prod = (int64_t)a * b;
#ifdef FIXMATH_NO_ROUNDING
	return (fix16_t)(prod >> 16);
#else
	if (prod < 0)
		prod--;
	return (fix16_t)((prod >> 16) + ((prod & 0x8000LL) >> 15));
#endif
}

static inline int32_t _fix16_barrett_div_i32(int32_t x, uint32_t mul_k, unsigned shift_k)
{
	uint32_t ax = (x < 0) ? (0u - (uint32_t)x) : (uint32_t)x;
	uint32_t q  = (uint32_t)(((uint64_t)ax * mul_k) >> shift_k);
	return (x < 0) ? (int32_t)(0u - q) : (int32_t)q;
}
#endif

// Keep 1/256-raw units until after folding, including the fractional part of each turn.
static int32_t reduce_angle(fix16_t inAngle)
{
#if !defined(FIXMATH_NO_64BIT) && !defined(FIXMATH_OPTIMIZE_8BIT)
	int32_t turns = _fix16_barrett_div_i32(inAngle, 2734259989UL, 50u); // |turns| <= 5215
	int32_t rem   = inAngle - turns * 411775;
	int32_t angle = rem * 256 + _fix16_div256_trunc_i32(turns * 10991); // 411775 raw - 2*pi ~= 10991 / 65536 raw
#else
	int32_t turns = inAngle / 411775; // |turns| <= 5215
	int32_t angle = (inAngle % 411775) * 256 + turns * 10991 / 256; // 411775 raw - 2*pi ~= 10991 / 65536 raw
#endif
	if(angle > 52707179)
		angle -= 105414357;
	else if(angle < -52707179)
		angle += 105414357;
	return angle;
}

static fix16_t fold_angle(int32_t angle)
{
	if(angle > 26353589)
		angle = 52707179 - angle;
	else if(angle < -26353589)
		angle = -52707179 - angle;
	#ifndef FIXMATH_NO_ROUNDING
	angle += angle < 0 ? -128 : 128;
	#endif
#if !defined(FIXMATH_NO_64BIT) && !defined(FIXMATH_OPTIMIZE_8BIT)
	return _fix16_div256_trunc_i32(angle);
#else
	return angle / 256;
#endif
}

fix16_t fix16_sin_parabola(fix16_t inAngle)
{
	inAngle = fold_angle(reduce_angle(inAngle));

	fix16_t abs_inAngle, retval;
	fix16_t mask;
	#ifndef FIXMATH_FAST_SIN
	fix16_t abs_retval;
	#endif

	/* Absolute function */
	mask = (inAngle >> (sizeof(fix16_t)*CHAR_BIT-1));
	abs_inAngle = (inAngle + mask) ^ mask;
	
	/* On 0->PI, sin looks like x² that is :
	   - centered on PI/2,
	   - equals 1 on PI/2,
	   - equals 0 on 0 and PI
	  that means :  4/PI * x  - 4/PI² * x²
	  Use abs(x) to handle (-PI) -> 0 zone.
	 */
	retval = fix16_mul(FOUR_DIV_PI, inAngle) + fix16_mul( fix16_mul(_FOUR_DIV_PI2, inAngle), abs_inAngle );
	/* At this point, retval equals sin(inAngle) on important points ( -PI, -PI/2, 0, PI/2, PI),
	   but is not very precise between these points
	 */
	#ifndef FIXMATH_FAST_SIN
	/* Absolute value of retval */
	mask = (retval >> (sizeof(fix16_t)*CHAR_BIT-1));
	abs_retval = (retval + mask) ^ mask;
	/* So improve its precision by adding some x^4 component to retval */
	retval += fix16_mul(X4_CORRECTION_COMPONENT, fix16_mul(retval, abs_retval) - retval );
	#endif
	return fix16_clamp(retval, -fix16_one, fix16_one);
}

static fix16_t _fix16_sin(int32_t angle)
{
	fix16_t inAngle = fold_angle(angle);
	fix16_t tempAngle = inAngle;

	#ifdef FIXMATH_SIN_LUT
	if(tempAngle < 0)
		tempAngle = -tempAngle;
	fix16_t tempOut = (tempAngle >= _fix16_sin_lut_count ? fix16_one : _fix16_sin_lut[tempAngle]);
	if(inAngle < 0)
		tempOut = -tempOut;
	#else
	#ifndef FIXMATH_NO_CACHE
	fix16_t tempIndex = ((inAngle >> 5) & 0x00000FFF);
	if(_fix16_sin_cache_index[tempIndex] == inAngle)
		return _fix16_sin_cache_value[tempIndex];
	#endif

	#ifndef FIXMATH_FAST_SIN // Taylor series through x^9 on [-pi/2, pi/2].
	/* Note: |tempAngle| <= 102944 (~pi/2), so |x^11| <= 9414819 < 39916800
	 * and the x^11 / 11! term is identically 0 in Q16.16.
	 */
	#if !defined(FIXMATH_NO_64BIT) && !defined(FIXMATH_OPTIMIZE_8BIT)
	fix16_t tempAngleSq = _fix16_trig_mul_no_ovf(tempAngle, tempAngle);
	fix16_t tempOut = tempAngle;
	tempAngle = _fix16_trig_mul_no_ovf(tempAngle, tempAngleSq);
	tempOut -= _fix16_barrett_div_i32(tempAngle, 715827883UL, 32u); // / 6
	tempAngle = _fix16_trig_mul_no_ovf(tempAngle, tempAngleSq);
	tempOut += _fix16_barrett_div_i32(tempAngle, 35791395UL, 32u);  // / 120
	tempAngle = _fix16_trig_mul_no_ovf(tempAngle, tempAngleSq);
	tempOut -= _fix16_barrett_div_i32(tempAngle, 13634817UL, 36u);  // / 5040
	tempAngle = _fix16_trig_mul_no_ovf(tempAngle, tempAngleSq);
	tempOut += _fix16_barrett_div_i32(tempAngle, 3029960UL, 40u);   // / 362880
	#else
	fix16_t tempAngleSq = fix16_mul(tempAngle, tempAngle);
	fix16_t tempOut = tempAngle;
	tempAngle = fix16_mul(tempAngle, tempAngleSq);
	tempOut -= (tempAngle / 6);
	tempAngle = fix16_mul(tempAngle, tempAngleSq);
	tempOut += (tempAngle / 120);
	tempAngle = fix16_mul(tempAngle, tempAngleSq);
	tempOut -= (tempAngle / 5040);
	tempAngle = fix16_mul(tempAngle, tempAngleSq);
	tempOut += (tempAngle / 362880);
	#endif
	#else // Lower-degree polynomial for the approximate fast path.
	fix16_t tempAngleSq = fix16_mul(tempAngle, tempAngle);
	fix16_t tempOut;
	tempOut = fix16_mul(-13, tempAngleSq) + 546;
	tempOut = fix16_mul(tempOut, tempAngleSq) - 10923;
	tempOut = fix16_mul(tempOut, tempAngleSq) + 65536;
	tempOut = fix16_mul(tempOut, tempAngle);
	#endif

	// Rounding may step just past 1 near pi/2.
	if(tempOut > fix16_one)
		tempOut = fix16_one;
	else if(tempOut < -fix16_one)
		tempOut = -fix16_one;

	#ifndef FIXMATH_NO_CACHE
	_fix16_sin_cache_index[tempIndex] = inAngle;
	_fix16_sin_cache_value[tempIndex] = tempOut;
	#endif
	#endif

	return tempOut;
}

fix16_t fix16_sin(fix16_t inAngle)
{
	return _fix16_sin(reduce_angle(inAngle));
}

fix16_t fix16_cos(fix16_t inAngle)
{
	// cos(x) = sin(pi/2 - |x|). Take the magnitude only after reduction.
	return _fix16_sin(26353589 - fix16_abs(reduce_angle(inAngle)));
}

fix16_t fix16_tan(fix16_t inAngle)
{
	fix16_t numerator, denominator = fix16_cos(inAngle);
	if(fix16_abs(denominator) <= 256)
	{
		// Near a pole, cot(d) differs from 1/d by less than 0.002.
		// Keep the distance in 1/18234 raw units until division, rather than rounding cosine.
		uint32_t magnitude = fix_abs(inAngle);
		#if !defined(FIXMATH_NO_64BIT) && !defined(FIXMATH_OPTIMIZE_8BIT)
		int32_t periods = (int32_t)(((uint64_t)magnitude * 2734266629ULL) >> 49);
		int32_t remainder = (int32_t)(magnitude - (uint32_t)periods * (uint32_t)fix16_pi);
		#else
		int32_t periods = magnitude / fix16_pi;
		int32_t remainder = magnitude % fix16_pi;
		#endif
		// pi is fix16_pi + 3794/9117 raw to within 1.3e-9 raw.
		denominator = (fix16_pi - 2 * remainder) * 9117 + (2 * periods + 1) * 3794;
		numerator = (inAngle < 0 ? -fix16_one : fix16_one) * 18234;
	}
	else
		numerator = fix16_sin(inAngle);

	#ifndef FIXMATH_NO_OVERFLOW
	return fix16_sdiv(numerator, denominator);
	#else
	return fix16_div(numerator, denominator);
	#endif
}

fix16_t fix16_asin(fix16_t x)
{
	if((x > fix16_one)
		|| (x < -fix16_one))
		return 0;

	/* Handle boundary cases to avoid division by zero.
	 * The formula asin(x) = atan(x / sqrt(1 - x²)) has a singularity at x = ±1
	 * because sqrt(1 - 1) = 0, causing division by zero.
	 */
	if(x == fix16_one)
		return (fix16_pi >> 1);  /* π/2 */
	if(x == -fix16_one)
		return -(fix16_pi >> 1); /* -π/2 */

	fix16_t out;
	out = (fix16_one - fix16_mul(x, x));
	out = fix16_div(x, fix16_sqrt(out));
	out = fix16_atan(out);
	return out;
}

fix16_t fix16_acos(fix16_t x)
{
	return ((fix16_pi >> 1) - fix16_asin(x));
}

fix16_t fix16_atan2(fix16_t inY , fix16_t inX)
{
	fix16_t abs_inY, angle, r, r_3;

	/* Handle the singularity at (0, 0).
	 * IEEE 754-2008 specifies that atan2(±0, ±0) should return specific values,
	 * but for simplicity and compatibility, we return 0.
	 * This also avoids division by zero in the algorithm below.
	 */
	if (inX == 0 && inY == 0)
		return 0;

	#ifndef FIXMATH_NO_CACHE
	uintptr_t hash = (inX ^ inY);
	hash ^= hash >> 20;
	hash &= 0x0FFF;
	if((_fix16_atan_cache_index[0][hash] == inX) && (_fix16_atan_cache_index[1][hash] == inY))
		return _fix16_atan_cache_value[hash];
	#endif

	fix16_t x = inX;
	uint32_t abs_x = inX < 0 ? 0u - (uint32_t)inX : (uint32_t)inX;
	uint32_t abs_y = inY < 0 ? 0u - (uint32_t)inY : (uint32_t)inY;
	/* Scale large coordinates to keep sums representable. */
	if (abs_x > (uint32_t)fix16_maximum
		|| abs_y > (uint32_t)fix16_maximum - abs_x)
	{
		unsigned shift = ((abs_x >> 1) + (abs_y >> 1) > (uint32_t)fix16_maximum) ? 2u : 1u;
		abs_x >>= shift;
		abs_y >>= shift;
		x = (inX < 0) ? (fix16_t)(0u - abs_x) : (fix16_t)abs_x;
	}

	abs_inY = (fix16_t)abs_y;

	if (inX >= 0)
	{
		r = fix16_div((x - abs_inY), (x + abs_inY));
	}
	else
	{
		r = fix16_div((x + abs_inY), (abs_inY - x));
	}
	#if !defined(FIXMATH_NO_64BIT) && !defined(FIXMATH_OPTIMIZE_8BIT)
	/* |r| <= fix16_one, so none of these products can overflow. */
	r_3 = _fix16_trig_mul_no_ovf(_fix16_trig_mul_no_ovf(r, r), r);
	angle = _fix16_trig_mul_no_ovf(0x00003240, r_3)
		- _fix16_trig_mul_no_ovf(0x0000FB50, r)
		+ (inX >= 0 ? PI_DIV_4 : THREE_PI_DIV_4);
	#else
	r_3 = fix16_mul(fix16_mul(r, r), r);
	angle = fix16_mul(0x00003240, r_3)
		- fix16_mul(0x0000FB50, r)
		+ (inX >= 0 ? PI_DIV_4 : THREE_PI_DIV_4);
	#endif
	if (inY < 0)
	{
		angle = -angle;
	}

	#ifndef FIXMATH_NO_CACHE
	_fix16_atan_cache_index[0][hash] = inX;
	_fix16_atan_cache_index[1][hash] = inY;
	_fix16_atan_cache_value[hash] = angle;
	#endif

	return angle;
}

fix16_t fix16_atan(fix16_t x)
{
	return fix16_atan2(x, fix16_one);
}
