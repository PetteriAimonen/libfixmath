#include <stdio.h>
#include <inttypes.h>
#include "interface.h"

void print_value(const char *label, int32_t value)
{
    printf("%-20s %6" PRId32 "\n", label, value);
}

void print(const char *label, cyclecount_t *count)
{
    if (!count->count)
    {
        printf("%-20s n/a\n", label);
        return;
    }
    printf("%-20s %6" PRIu32 " %6" PRIu32 " %6" PRIu32 "\n", label, count->min, count->sum / count->count, count->max);
}
