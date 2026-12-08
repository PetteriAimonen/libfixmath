#include "fix16.h"
#ifdef __KERNEL__
#include <linux/types.h>
#else
#include <stdbool.h>
#endif
#if defined(FIXMATH_NO_CTYPE) || defined(__KERNEL__)
static inline int isdigit(int c)
{
    return c >= '0' && c <= '9';
}

static inline int isspace(int c)
{
    return c == ' ' || c == '\r' || c == '\n' || c == '\t' || c == '\v' || c == '\f';
}
#else
#include <ctype.h>
#endif

static const uint32_t scales[8] = {
    /* 5 decimals is enough for full fix16_t precision */
    1, 10, 100, 1000, 10000, 100000, 100000, 100000
};

static char *itoa_loop(char *buf, uint32_t scale, uint32_t value, bool skip)
{
    while (scale)
    {
        unsigned digit = (value / scale);
    
        if (!skip || digit || scale == 1)
        {
            skip = false;
            *buf++ = '0' + digit;
            value %= scale;
        }
        
        scale /= 10;
    }
    return buf;
}

void fix16_to_str(fix16_t value, char *buf, int decimals)
{
    uint32_t uvalue = (value >= 0) ? (uint32_t)value : -(uint32_t)value;
    if (value < 0)
        *buf++ = '-';

    /* Separate the integer and decimal parts of the value */
    unsigned intpart = uvalue >> 16;
    uint32_t fracpart = uvalue & 0xFFFF;
    uint32_t scale = scales[decimals & 7];
    fracpart = fix16_mul(fracpart, scale);
    
    if (fracpart >= scale)
    {
        /* Handle carry from decimal part */
        intpart++;
        fracpart -= scale;    
    }
    
    /* Format integer part */
    buf = itoa_loop(buf, 10000, intpart, true);
    
    /* Format decimal part (if any) */
    if (scale != 1)
    {
        *buf++ = '.';
        buf = itoa_loop(buf, scale / 10, fracpart, false);
    }
    
    *buf = '\0';
}

fix16_t fix16_from_str(const char *buf)
{
    while (isspace((unsigned char) *buf))
        buf++;
    
    /* Decode the sign */
    bool negative = (*buf == '-');
    if (*buf == '+' || *buf == '-')
        buf++;

    /* Decode the integer part */
    uint32_t intpart = 0;
    if (!isdigit((unsigned char) *buf))
        return fix16_overflow;
    while (isdigit((unsigned char) *buf))
    {
        intpart *= 10;
        intpart += *buf++ - '0';
        #ifndef FIXMATH_NO_OVERFLOW
        if (intpart > 32768 || (!negative && intpart > 32767))
            return fix16_overflow;
        #endif
    }
    
    uint32_t value = intpart << 16;
    
    /* Decode the decimal part */
    if (*buf == '.' || *buf == ',')
    {
        const char *first = ++buf;
        while (isdigit((unsigned char) *buf))
            buf++;
        
        // Fold from the last digit: fracpart = floor(fraction * 2^17) < 2^17.
        uint32_t fracpart = 0;
        const char *digit = buf;
        while (digit != first)
            fracpart = (fracpart + ((uint32_t)(*--digit - '0') << 17)) / 10;
        
        #ifndef FIXMATH_NO_ROUNDING
        fracpart++;
        #endif
        value += fracpart >> 1;
    }
    
    /* Verify that there is no garbage left over */
    while (*buf != '\0')
    {
        if (!isspace((unsigned char) *buf))
            return fix16_overflow;
        
        buf++;
    }
    
    #ifndef FIXMATH_NO_OVERFLOW
    if (value > (negative ? 0x80000000u : 0x7FFFFFFFu))
        return fix16_overflow;
    #endif

    if (negative && value == 0x80000000u)
        return fix16_minimum;
    return negative ? -(fix16_t)value : (fix16_t)value;
}

