#include "hiclock.h"
#include <inttypes.h>
#include <libfixmath/fixmath.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define EXP
//#define ATAN
//#define SIN
//#define SQRT

#ifdef EXP
#define fix_func     fix16_exp
#define fix_func_str "fix16_exp"
#define flt_func     expf
#define flt_func_str "expf"
#endif

#ifdef ATAN
#define fix_func     fix16_atan
#define fix_func_str "fix16_atan"
#define flt_func     atanf
#define flt_func_str "atanf"
#endif

#ifdef SIN
#define fix_func     fix16_sin
#define fix_func_str "fix16_sin"
#define flt_func     sinf
#define flt_func_str "sinf"
#endif

#ifdef SQRT
#define fix_func     fix16_sqrt
#define fix_func_str "fix16_sqrt"
#define flt_func     sqrtf
#define flt_func_str "sqrtf"
#endif

int main(int argc, char **argv)
{
	printf("libfixmath test tool\n");

	hiclock_init();

	uintptr_t args = (1 << 8);
	uintptr_t iter = (1 << 8);
	uintptr_t pass = (1 << 8);

	uintptr_t i;
	srand(time(NULL));

	hiclock_t fix_duration = 0;
	hiclock_t flt_duration = 0;
	double fix_error = 0;
	uintptr_t error_count = 0;
	uintptr_t nonfinite_count = 0;

	uintptr_t k;
	for (k = 0; k < pass; k++)
	{
		fix16_t fix_args[args];
		for (i = 0; i < args; i++) fix_args[i] = (rand() ^ ((uint32_t)rand() << 16));
		fix16_t   fix_result[args];
		hiclock_t fix_start = hiclock();
		for (i = 0; i < iter; i++)
		{
			uintptr_t j;
			for (j = 0; j < args; j++) fix_result[j] = fix_func(fix_args[j]);
		}
		hiclock_t fix_end = hiclock();

		float flt_args[args];
		for (i = 0; i < args; i++) flt_args[i] = fix16_to_float(fix_args[i]);
		float flt_result[args];
		hiclock_t flt_start = hiclock();
		for (i = 0; i < iter; i++)
		{
			uintptr_t j;
			for (j = 0; j < args; j++) flt_result[j] = flt_func(flt_args[j]);
		}
		hiclock_t flt_end = hiclock();

		// Compare in real units without clamping or converting the floating reference to fix16_t.
		for (i = 0; i < args; i++)
		{
			if (isfinite(flt_result[i]))
			{
				fix_error += fabs((double)flt_result[i] - fix16_to_dbl(fix_result[i]));
				error_count++;
			}
			else
				nonfinite_count++;
		}
		flt_duration += (flt_end - flt_start);
		fix_duration += (fix_end - fix_start);
	}

	printf("%16s: %08" PRIuHICLOCK " @ %" PRIu64 "Hz\n", flt_func_str, flt_duration, (uint64_t)HICLOCKS_PER_SEC);
	printf("%16s: %08" PRIuHICLOCK " @ %" PRIu64 "Hz\n", fix_func_str, fix_duration, (uint64_t)HICLOCKS_PER_SEC);
	int64_t difference = (int64_t)flt_duration - (int64_t)fix_duration;
	if (flt_duration)
		printf("      Difference: %08" PRId64 " (% 3.2f%%)\n", difference, (difference * 100.0) / flt_duration);
	else
		printf("      Difference: %08" PRId64 " (n/a)\n", difference);
	if (error_count)
		printf("  Mean abs error: %.9g (%" PRIuPTR " finite samples, %" PRIuPTR " non-finite excluded)\n", fix_error / error_count, error_count, nonfinite_count);
	else
		printf("  Mean abs error: n/a (0 finite samples, %" PRIuPTR " non-finite excluded)\n", nonfinite_count);

	return EXIT_SUCCESS;
}
