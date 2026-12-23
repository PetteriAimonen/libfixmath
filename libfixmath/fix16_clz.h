#ifndef __libfixmath_fix16_clz_h__
#define __libfixmath_fix16_clz_h__

#ifdef __cplusplus
extern "C"
{
#endif

#ifdef __KERNEL__
#include <linux/types.h>
#else
#include <stdint.h>
#endif

/* Count leading zero bits in a 32-bit unsigned integer (returns 32 for 0).
 * Uses __builtin_clzl on GCC/Clang (unsigned long is >= 32 bits in C) so
 * 16-bit int targets such as AVR never truncate the input.
 */
static inline uint8_t fix16_clz32(uint32_t x)
{
	if (x == 0)
		return 32;
#ifdef __GNUC__
	return (uint8_t)((unsigned)__builtin_clzl((unsigned long)x)
		- (unsigned)(8u * sizeof(unsigned long) - 32u));
#else
	uint8_t n = 0;
	if ((x & 0xFFFF0000UL) == 0) { n += 16; x <<= 16; }
	if ((x & 0xFF000000UL) == 0) { n += 8;  x <<= 8;  }
	if ((x & 0xF0000000UL) == 0) { n += 4;  x <<= 4;  }
	if ((x & 0xC0000000UL) == 0) { n += 2;  x <<= 2;  }
	if ((x & 0x80000000UL) == 0) { n += 1; }
	return n;
#endif
}

#ifdef __cplusplus
}
#endif

#endif
