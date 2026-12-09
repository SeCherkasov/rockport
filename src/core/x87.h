#pragma once

#include "core/original.h"

// The coprocessor instructions MSVC 7.1 wrote inline where GCC calls libm.
//
// `make calls` is the check that finds this, and the class is the same one
// `core/fill.h` closes for `memset` and `memcpy`: the original computes a sine
// with three bytes -- `fld`, `fsin`, `ret` -- and `__builtin_sinl` turns into a
// call into msvcrt. The answer is the same number; what is not the same is that
// we make a call where the game makes none. It costs the argument reduction the
// library does and the original does not, the register the call is entitled to
// take, and a trip through a DLL on a leaf that eleven callers reach per frame.
//
// The one behavioural difference is worth stating rather than hiding: `fsin`
// and `fcos` are only defined for arguments smaller than 2^63 in magnitude and
// leave the value untouched with C2 set beyond that, where the library reduces.
// MSVC emitted them bare, so the game already lives with it, and matching the
// game is the point.
//
// Every one of these is a single instruction, and the operands are named with
// the x87 stack constraints: "t" is st(0) and "u" is st(1).

namespace nfs {

inline long double Sine(long double angle) {
    long double answer;
    __asm__("fsin" : "=t"(answer) : "0"(angle));
    return answer;
}

inline long double Cosine(long double angle) {
    long double answer;
    __asm__("fcos" : "=t"(answer) : "0"(angle));
    return answer;
}

inline long double SquareRoot(long double value) {
    long double answer;
    __asm__("fsqrt" : "=t"(answer) : "0"(value));
    return answer;
}

// `fsincos` replaces st(0) with the sine and pushes the cosine, so the cosine
// comes out of st(0) and the sine out of st(1).
inline void SineAndCosine(long double angle, long double& sine, long double& cosine) {
    long double sineOut;
    long double cosineOut;
    __asm__("fsincos" : "=t"(cosineOut), "=u"(sineOut) : "0"(angle));
    sine = sineOut;
    cosine = cosineOut;
}

// The arc tangent of a quotient, which is one instruction as well: `fpatan`
// takes the numerator in st(1) and the denominator in st(0) and leaves the
// angle behind.
inline long double ArcTangent(long double numerator, long double denominator) {
    long double answer;
    __asm__("fpatan" : "=t"(answer) : "0"(denominator), "u"(numerator) : "st(1)");
    return answer;
}

}  // namespace nfs
