# libfixmath

This is a mirror of the libfixmath's original SVN repository on Google Code.

**Not actively maintained, pull requests welcome.**

Libfixmath implements Q16.16 format fixed point operations in C.

License: <a href="http://www.opensource.org/licenses/mit-license.php">MIT</a>

# Conversions

`fix16_to_int` rounds to the nearest integer, ties away from zero: values from 32767.5 through `fix16_maximum` give 32768, so the range is [-32768, 32768]. A 16-bit `int` (for example AVR) cannot hold 32768, so there these values saturate to `INT_MAX` (32767); with `FIXMATH_NO_OVERFLOW` this check is omitted and such inputs must be avoided. The return type remains `int`, preserving existing `int (*)(fix16_t)` function pointers and `int` result variables without an ABI change. With `FIXMATH_NO_ROUNDING` it returns `a >> 16`, which is floor where right shift is arithmetic, and the range is [-32768, 32767].

In C++, `Fix16` overloads on `fix16_t` take raw Q16.16 bits and overloads on `int16_t` take whole numbers: `Fix16(fix16_t(1))` stores raw 1, while `Fix16(int16_t(1))` stores raw 65536. Construction, assignment, arithmetic and comparison operands follow the same rule. A plain `int` argument is raw where `int32_t` is `int`, a whole number where `int16_t` is `int` (AVR), and ambiguous where neither is (GCC arm-none-eabi, where `int32_t` is `long`), so pass explicitly typed values.

`operator fix16_t()` returns raw bits and `operator int16_t()` returns the whole number from `fix16_to_int`. Since `int16_t` cannot hold 32768, `operator int16_t()` returns 32767 for all values from 32767.5 up; with rounding and `FIXMATH_NO_OVERFLOW` this check is omitted and such values must be avoided.

Floating operands are converted to Q16.16 before C++ comparison, as in construction, assignment and arithmetic, so distinct floating values may compare equal. `float` uses `fix16_from_float`: nearest with ties away from zero, or truncation toward zero with `FIXMATH_NO_ROUNDING`. `double` uses `fix16_from_dbl`, which rounds to nearest, ties away from zero, regardless of `FIXMATH_NO_ROUNDING`. Floating conversions require finite inputs whose scaled and rounded values fit in `fix16_t`.

# Options

Configuration options are compile definitions that are checked by the preprocessor with `#ifdef` and `#ifndef`.  All of these are undefined by default.

#### `FIXMATH_FAST_SIN`

- `#ifndef`: Most accurate version, accurate to ~2.1%.
- `#ifdef`: Fast implementation, runs at 159% the speed of above 'accurate' version with a slightly lower accuracy of ~2.3%.

#### `FIXMATH_FFT_TWIDDLE_TABLE`

- `#ifndef`: Compute twiddle factors on the fly inside `butterfly()` without stack tables (small stack footprint, suitable for memory-constrained embedded targets).
- `#ifdef`: Precompute twiddle factors once per `fix16_fft()` call into two stack-allocated `fix16_t` arrays of length `FIXMATH_FFT_TWIDDLE_MAX_HALF` (default `512`, supporting transforms up to `2 * FIXMATH_FFT_TWIDDLE_MAX_HALF` = `1024` points; larger transforms fall back to `butterfly()`).

When `FIXMATH_FFT_TWIDDLE_TABLE` is enabled, `fix16_fft()` can reserve up to `2 * FIXMATH_FFT_TWIDDLE_MAX_HALF * sizeof(fix16_t)` bytes on the stack (`4096` bytes by default). Define `FIXMATH_FFT_TWIDDLE_MAX_HALF` to tune the maximum half-transform size and stack usage (for example `128` for `1024` bytes of stack supporting up to 256-point transforms).

#### `FIXMATH_NO_64BIT`

- `#ifndef`: For compilers/platforms that have `uint64_t`.
- `#ifdef`: For compilers/platforms that do not have `uint64_t`.

#### `FIXMATH_NO_CACHE`

- `#ifndef`: Use static memory caches for exponents (32KB) and trigonometry (80KB). 
- `#ifdef`: Do not use caches.

The caches are updated without synchronization. Define `FIXMATH_NO_CACHE` if `fix16_exp()`, `fix16_log()`, `fix16_fft()` or the trigonometric functions can run concurrently, for example from threads or interrupt handlers.

#### `FIXMATH_NO_HARD_DIVISION`

Note: will be automatically defined if `FIXMATH_OPTIMIZE_8BIT` is defined.

- `#ifndef`: For platforms that have hardware integer division.
- `#ifdef`: For platforms that do not have hardware integer division.

#### `FIXMATH_NO_OVERFLOW`

- `#ifndef`: Check for overflow and return the overflow constants. 
- `#ifdef`: Do not check for overflow.

#### `FIXMATH_NO_ROUNDING`

- `#ifndef`: Use rounding. 
- `#ifdef`: Do not use rounding.

`F16()`, `F16C()` and `fix16_from_dbl()` always round to the nearest value.

#### `FIXMATH_OPTIMIZE_8BIT`

- `#ifndef`: Do not optimize for processors with 8-bit multiplication like Atmel AVR. 
- `#ifdef`: Optimize for processors like Atmel AVR.  Also defines `FIXMATH_NO_HARD_DIVISION` automatically in `fix16.h`.

# Include the `libfixmath` library in your CMake Project

The simplest way to use `libfixmath` as a dependency is with CMake's [FetchContent API](https://cmake.org/cmake/help/latest/module/FetchContent.html).
Options that affect public headers must also reach consumers, so the example uses `PUBLIC` compile definitions.

```cmake
include(FetchContent)
FetchContent_Declare(
    libfixmath
    GIT_REPOSITORY https://github.com/PetteriAimonen/libfixmath.git
    GIT_TAG <the long git hash of the version you want>
)
FetchContent_MakeAvailable(libfixmath)

target_compile_definitions(libfixmath PUBLIC
    # FIXMATH_FAST_SIN
    # FIXMATH_FFT_TWIDDLE_TABLE
    # FIXMATH_NO_64BIT
    # FIXMATH_NO_CACHE
    # FIXMATH_NO_HARD_DIVISION
    # FIXMATH_NO_OVERFLOW
    # FIXMATH_NO_ROUNDING
    # FIXMATH_OPTIMIZE_8BIT
)

target_link_libraries(my_cmake_project PRIVATE libfixmath)
```

When configuring this repository directly, use `-DBUILD_TESTING=OFF` to omit test targets.
Tests use fatal undefined behavior checks by default, except on Darwin PPC. If the toolchain cannot compile and link UBSan, configuration fails; use `-DFIXMATH_SANITIZE_TESTS=OFF` explicitly to run unsanitized tests instead.