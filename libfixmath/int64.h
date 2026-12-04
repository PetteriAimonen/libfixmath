#ifndef __libfixmath_int64_h__
#define __libfixmath_int64_h__

#ifdef __cplusplus
extern "C"
{
#endif

#ifdef __KERNEL__
#include <linux/types.h>
#else
#include <stdint.h>
#endif

// Arithmetic results must be representable in signed 64 bits.
// Signed right shifts and uint32_t-to-int32_t conversions use two's-complement semantics.
// Shift counts are -63..63; negative counts mean arithmetic right shift.
// Division requires a nonzero divisor and excludes INT64_MIN / -1.
#ifndef FIXMATH_NO_64BIT
static inline  int64_t int64_const(int32_t hi, uint32_t lo) { return (int64_t)hi * 4294967296LL + lo; }
static inline  int64_t int64_from_int32(int32_t x) { return (int64_t)x; }
static inline  int32_t int64_hi(int64_t x) { return (x >> 32); }
static inline uint32_t int64_lo(int64_t x) { return (x & ((1ULL << 32) - 1)); }

static inline int64_t int64_add(int64_t x, int64_t y)   { return (x + y);  }
static inline int64_t int64_neg(int64_t x)              { return (-x);     }
static inline int64_t int64_sub(int64_t x, int64_t y)   { return (x - y);  }
static inline int64_t int64_shift(int64_t x, int8_t y) {
	if(y <= 0)
		return x >> -y;
	return (x * ((int64_t)1 << (y - 1))) * 2;
}

static inline int64_t int64_mul_i32_i32(int32_t x, int32_t y) { return ((int64_t)x * y);  }
static inline int64_t int64_mul_i64_i32(int64_t x, int32_t y) { return (x * y);  }

static inline int64_t int64_div_i64_i32(int64_t x, int32_t y) { return (x / y);  }

static inline int int64_cmp_eq(int64_t x, int64_t y) { return (x == y); }
static inline int int64_cmp_ne(int64_t x, int64_t y) { return (x != y); }
static inline int int64_cmp_gt(int64_t x, int64_t y) { return (x >  y); }
static inline int int64_cmp_ge(int64_t x, int64_t y) { return (x >= y); }
static inline int int64_cmp_lt(int64_t x, int64_t y) { return (x <  y); }
static inline int int64_cmp_le(int64_t x, int64_t y) { return (x <= y); }
#else

typedef struct {
	 int32_t hi;
	uint32_t lo;
} _int64_t;

static inline _int64_t int64_const(int32_t hi, uint32_t lo) { _int64_t ret = { hi, lo }; return ret; }
static inline _int64_t int64_from_int32(int32_t x) { return int64_const((x < 0 ? -1 : 0), (uint32_t)x); }
static inline   int32_t int64_hi(_int64_t x) { return x.hi; }
static inline  uint32_t int64_lo(_int64_t x) { return x.lo; }

static inline int int64_cmp_eq(_int64_t x, _int64_t y) { return ((x.hi == y.hi) && (x.lo == y.lo)); }
static inline int int64_cmp_ne(_int64_t x, _int64_t y) { return ((x.hi != y.hi) || (x.lo != y.lo)); }
static inline int int64_cmp_gt(_int64_t x, _int64_t y) { return ((x.hi > y.hi) || ((x.hi == y.hi) && (x.lo >  y.lo))); }
static inline int int64_cmp_ge(_int64_t x, _int64_t y) { return ((x.hi > y.hi) || ((x.hi == y.hi) && (x.lo >= y.lo))); }
static inline int int64_cmp_lt(_int64_t x, _int64_t y) { return ((x.hi < y.hi) || ((x.hi == y.hi) && (x.lo <  y.lo))); }
static inline int int64_cmp_le(_int64_t x, _int64_t y) { return ((x.hi < y.hi) || ((x.hi == y.hi) && (x.lo <= y.lo))); }

static inline _int64_t int64_add(_int64_t x, _int64_t y) {
	_int64_t ret;
	uint32_t hi = (uint32_t)x.hi + y.hi;
	ret.lo = x.lo + y.lo;
	if((ret.lo < x.lo) || (ret.lo < y.lo))
		hi++;
	ret.hi = hi;
	return ret;
}

static inline _int64_t int64_neg(_int64_t x) {
	_int64_t ret;
	uint32_t hi = ~(uint32_t)x.hi;
	ret.lo = ~x.lo + 1;
	if(ret.lo == 0)
		hi++;
	ret.hi = hi;
	return ret;
}

static inline _int64_t int64_sub(_int64_t x, _int64_t y) {
	return int64_add(x, int64_neg(y));
}

static inline _int64_t int64_shift(_int64_t x, int8_t y) {
	_int64_t ret = {0,0};
	if(y == 0)
		return x;
	if(y >= 64 || y <= -64)
		return ret;
	if(y >= 32) {
		ret.hi = (x.lo << (y - 32));
	} 
	else if(y > 0) {
		ret.hi = ((uint32_t)x.hi << y) | (x.lo >> (32 - y));
		ret.lo = (x.lo << y);
	}
	else {
		y = -y;
		if(y >= 32){
			ret.lo = (x.hi >> (y - 32));
			ret.hi = (x.hi < 0) ? -1 : 0;
		} else {
			ret.lo = (x.lo >> y) | ((uint32_t)x.hi << (32 - y));
		  ret.hi = (x.hi >> y);
		}
	}
	return ret;
}

static inline _int64_t int64_mul_i32_i32(int32_t x, int32_t y) {
	 int16_t hi[2] = { (int16_t)(x >> 16), (int16_t)(y >> 16) };
	uint16_t lo[2] = { (uint16_t)x, (uint16_t)y };

	 int32_t r_hi = (int32_t)hi[0] * hi[1];
	uint32_t r_lo = (uint32_t)lo[0] * lo[1];

	// Each cross product fits in int32_t, but their sum may need 33 bits.
	_int64_t r_md = int64_add(int64_from_int32((int32_t)hi[0] * lo[1]),
	                            int64_from_int32((int32_t)hi[1] * lo[0]));
	return int64_add(int64_const(r_hi, r_lo), int64_shift(r_md, 16));
}

static inline _int64_t int64_mul_i64_i32(_int64_t x, int32_t y) {
	int neg = ((x.hi ^ y) < 0);
	if(x.hi < 0)
		x = int64_neg(x);
	uint32_t ypos = (y < 0)? (-(uint32_t)y) : ((uint32_t)y);

	uint32_t _x[4] = { (x.lo & 0xFFFF), (x.lo >> 16), ((uint32_t)x.hi & 0xFFFF), ((uint32_t)x.hi >> 16) };
	uint32_t _y[2] = { (ypos & 0xFFFF), (ypos >> 16) };

	uint32_t r[4];
	r[0] = (_x[0] * _y[0]);
	r[1] = (_x[1] * _y[0]);
	uint32_t temp_r1 = r[1];
	r[1] += (_x[0] * _y[1]);
	r[2] = (_x[2] * _y[0]) + (_x[1] * _y[1]);
	r[3] = (_x[3] * _y[0]) + (_x[2] * _y[1]);
	// Detect carry bit in r[1]. r[0] can't carry, and r[2]/r[3] don't matter.
	if(r[1] < temp_r1)
		r[3] ++;

	_int64_t middle = int64_shift(int64_const(0, r[1]), 16);
	_int64_t ret;
	ret.lo = r[0];
	ret.hi = (r[3] << 16) + r[2];
	ret = int64_add(ret, middle);
	return (neg ? int64_neg(ret) : ret);
}

static inline _int64_t int64_div_i64_i32(_int64_t x, int32_t y) {
	int neg = ((x.hi ^ y) < 0);
	if(x.hi < 0)
		x = int64_neg(x);
	uint32_t divisor = (y < 0) ? -(uint32_t)y : (uint32_t)y;
	uint32_t hi = (uint32_t)x.hi;
	uint32_t remainder = hi % divisor;
	_int64_t ret = int64_const(hi / divisor, 0);

	// remainder < divisor <= 2^31, so appending a bit fits in uint32_t.
	int bit;
	for(bit = 31; bit >= 0; bit--) {
		remainder = (remainder << 1) | ((x.lo >> bit) & 1);
		if(remainder >= divisor) {
			remainder -= divisor;
			ret.lo |= (uint32_t)1 << bit;
		}
	}
	return (neg ? int64_neg(ret) : ret);
}

#define int64_t _int64_t

#endif

#ifdef __cplusplus
}
#endif

#endif
