#include <stdio.h>
#include <string.h>
#include <xmmintrin.h>

#include "case.h"
#include "core/original.h"
#include "game/math/scalar/rounding.h"
#include "twin.h"

// Original rounding, SSE2 exponential and snapped count formatting.
//
// Округления проходят все три дороги: SSE2 (флаг 0x009C5310 поднят, все
// исключения замаскированы), x87 через флаг, опущенный в ноль, и x87 через
// MXCSR с одним снятым битом маски. Не-число уходит в отчёт 0x007D7CB0; его
// крючок в 0x00906CD0 подменён своим, который пишет в ответ записи
// заметное число и говорит «обработано» — так проверяется, что ответом
// служит слот аргумента, и errno (импорт TLS) не трогается. В x87-дорогу
// не-числа не подаются: там отчёт идёт другим путём, через errno.
//
// SpellSnapped — счёт в тиках, масштаб как слово, текст через 0x006547A0 и
// PrintToString; сверяются буфер и слово счёта при трёх управляющих
// словах x87 (точность 24, 53 и 64 бита), потому что вся арифметика до
// _ftol идёт широкой.

namespace nfs::math {
// The typed kernel behind the exponential dispatcher uses the same double input.
double ExponentialSse2(const double& argument);
void NFS_THISCALL SpellSnapped_65c810(int* self, char* out,
                                      unsigned scaleBits, unsigned flags);
}  // namespace nfs::math

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

void LoadControl(unsigned short control) {
    __asm__ volatile("fnclex\n\tfldcw %0" : : "m"(control));
}

// Крючок отчёта: ответ записи становится 42.5, отчёт считается
// обработанным.
int Hook(unsigned char* record) {
    const double marker = 42.5;
    memcpy(record + 0x18, &marker, 8);
    return 1;
}

double FromBits(unsigned long long bits) {
    double value;
    memcpy(&value, &bits, 8);
    return value;
}

const unsigned long long kSpecial[] = {
    0x0000000000000000ull,  // +0
    0x8000000000000000ull,  // -0
    0x7ff0000000000000ull,  // +Inf
    0xfff0000000000000ull,  // -Inf
    0x7ff8000000000000ull,  // QNaN
    0xfff8000000000000ull,  // -QNaN
    0x7ff0000000000001ull,  // SNaN
    0xfff4000000000000ull,  // -SNaN
    0x0000000000000001ull,  // наименьшая денормаль
    0x800fffffffffffffull,  // отрицательная денормаль
    0x0010000000000000ull,  // наименьшая нормаль
    0x3fefffffffffffffull,  // 1 - ulp
    0xbfefffffffffffffull,  // -(1 - ulp)
    0x3ff0000000000000ull,  // 1
    0xbff0000000000000ull,  // -1
    0x3ff0000000000001ull,  // 1 + ulp
    0xbff0000000000001ull,  // -(1 + ulp)
    0x4330000000000000ull,  // 2^52 (порог 0x433)
    0x432fffffffffffffull,  // 2^52 - 0.5
    0xc32fffffffffffffull,  // -(2^52 - 0.5)
    0x4330000000000001ull,  // 2^52 + 1
    0xc330000000000001ull,
    0x4340000000000000ull,  // 2^53 (экспонента 0x434 > 0x432)
    0xc340000000000000ull,
    0x7fefffffffffffffull,  // наибольшее
    0xffefffffffffffffull,
    0x3fe0000000000000ull,  // 0.5
    0xbfe0000000000000ull,
};

const double kDecimals[] = {
    0.1, -0.1, 0.3, -0.3, 0.7, -0.7, 0.9999999, -0.9999999, 1.1, -1.1,
    2.5, -2.5, 3.14159265358979, -3.14159265358979, 99.95, -99.95,
    123456.789, -123456.789, 1e10 + 0.3, -(1e10 + 0.3), 1e15 + 0.7,
    -(1e15 + 0.7), 4503599627370495.5, -4503599627370495.5, 1e300,
    -1e300, 1e-300, -1e-300, 7.0, -7.0, 65535.999, -65535.001,
};

struct Mode {
    const char* name;
    int sse2;
    unsigned csr;
    bool nans;
};

const Mode kModes[] = {
    {"sse2", 1, 0x1f80u, true},
    {"x87 по флагу", 0, 0x1f80u, false},
    {"x87 по MXCSR", 1, 0x1f00u, false},
};

using RoundFn = double(const double&);
// Аргумент подаётся двумя словами, мимо сопроцессора: загрузка денормали
// через fld поднимала бы флаг DE в слове состояния на стороне стенда.
using RoundBitsFn = double(unsigned long long);

__attribute__((target("sse"))) int RoundCase(const char* name, RoundFn* ours, unsigned address) {
    RoundBitsFn* const theirs = nfs::OriginalAt<RoundBitsFn>(address);
    void* const savedHook = Global<void*>(0x00906cd0u);
    Global<void*>(0x00906cd0u) = reinterpret_cast<void*>(&Hook);
    const unsigned saved = _mm_getcsr();
    const int savedFlag = Global<int>(0x009c5310u);
    int bad = 0;
    unsigned index = 0;
    for (const Mode& mode : kModes) {
        const unsigned total = sizeof kSpecial / sizeof kSpecial[0] +
                               sizeof kDecimals / sizeof kDecimals[0];
        for (unsigned k = 0; k < total; ++k, ++index) {
            unsigned long long bits;
            if (k < sizeof kSpecial / sizeof kSpecial[0]) {
                bits = kSpecial[k];
            } else {
                memcpy(&bits,
                       &kDecimals[k - sizeof kSpecial / sizeof kSpecial[0]],
                       8);
            }
            const double value = FromBits(bits);
            if (!mode.nans && value != value) {
                continue;
            }
            Global<int>(0x009c5310u) = mode.sse2;
            LoadControl(0x027f);
            _mm_setcsr(mode.csr);
            const double theirAnswer = theirs(bits);
            unsigned short theirStatus;
            __asm__ volatile("fnstsw %0" : "=m"(theirStatus));
            const unsigned theirCsr = _mm_getcsr();

            LoadControl(0x027f);
            _mm_setcsr(mode.csr);
            double input;
            memcpy(&input, &bits, sizeof input);
            const double ourAnswer = ours(input);
            unsigned short ourStatus;
            __asm__ volatile("fnstsw %0" : "=m"(ourStatus));
            const unsigned ourCsr = _mm_getcsr();
            _mm_setcsr(saved);

            char label[96];
            snprintf(label, sizeof label, "%s %s [%u] %.17g", name,
                     mode.name, index, value);
            bad += nfs::diff::CompareWords(label, &ourAnswer, &theirAnswer,
                                           8);
            // Флаги исключений: SSE2-путь поднимает их в MXCSR, x87 — в
            // слове состояния.
            const unsigned ourFlags = ourCsr & 0x3fu;
            const unsigned theirFlags = theirCsr & 0x3fu;
            bad += nfs::diff::CompareWords(label, &ourFlags, &theirFlags, 4);
            const unsigned short ourX87 = ourStatus & 0x3fu;
            const unsigned short theirX87 = theirStatus & 0x3fu;
            bad += nfs::diff::CompareWords(label, &ourX87, &theirX87, 2);
        }
    }
    Global<int>(0x009c5310u) = savedFlag;
    Global<void*>(0x00906cd0u) = savedHook;
    _mm_setcsr(saved);
    LoadControl(0x027f);
    return bad;
}

int RoundUpCase() {
    return RoundCase("ceil", &nfs::math::RoundUp, 0x007c9880);
}

int RoundDownCase() {
    return RoundCase("floor", &nfs::math::RoundDown, 0x007c99d0);
}

// ------------------------------------------------------------ exp

// The original kernel consumes XMM0 and a copy of the same bits on the stack.
__attribute__((target("sse2"))) long double CallOriginalExp(unsigned long long bits) {
    const unsigned low = static_cast<unsigned>(bits);
    const unsigned high = static_cast<unsigned>(bits >> 32);
    const unsigned target = 0x0086068eu;
    long double answer;
    __asm__ volatile("push %2\n\t"
                     "push %1\n\t"
                     "movq (%%esp), %%xmm0\n\t"
                     "call *%3\n\t"
                     "add $8, %%esp"
                     : "=t"(answer)
                     : "r"(low), "r"(high), "r"(target)
                     : "eax", "ecx", "edx", "memory", "cc", "xmm0",
                       "xmm1", "xmm2", "xmm3", "xmm4", "xmm5", "xmm6",
                       "xmm7");
    return answer;
}

__attribute__((target("sse2"))) int ExpCase() {
    void* const savedHook = Global<void*>(0x00906cd0u);
    Global<void*>(0x00906cd0u) = reinterpret_cast<void*>(&Hook);
    const unsigned savedCsr = _mm_getcsr();
    const double values[] = {
        0.0, 1.0, -1.0, 0.5, -0.5, 0.6931471805599453, 2.302585092994046,
        0.1, -0.1, 0.3, -0.7, 3.14159265358979, 10.0, -10.0, 20.5, -33.3,
        88.72283935546875, -87.33654022216797, 100.0, -100.0, 700.0,
        -700.0, 708.0, 709.0, 709.78, 709.782712893384, 709.79, 710.0,
        -708.0, -708.39, -708.4, -709.0, -709.1, -720.0, -740.0, -744.44,
        -745.0, -745.13, -745.2, -746.0, -800.0, 1000.0, -1000.0, 1023.99,
        -1023.99, 1024.0, -1024.0, 1e300, -1e300, 1e-20, -1e-20, 1e-17,
        -1e-17, 5.551115123125783e-17, 5.551115123125782e-17,
        -5.551115123125783e-17, 1e-300, 12.345678, -12.345678, 1.0 / 3.0,
        -2.0 / 3.0, 0.0001, 44.0, -44.0, 355.5, -355.5, 600.123,
        -600.123, 627.0, 640.0, -640.0, 663.0, -663.0};
    const unsigned long long specials[] = {
        0x8000000000000000ull, 0x7ff0000000000000ull, 0xfff0000000000000ull,
        0x7ff8000000000000ull, 0xfff8000000000000ull, 0x7ff0000000000001ull,
        0x7ff00000ffffffffull, 0x0000000000000001ull, 0x800fffffffffffffull,
        0x0010000000000000ull, 0x3c90000000000000ull, 0x3c8fffffffffffffull,
        0x408fffffffffffffull, 0x4090000000000000ull, 0xc08fffffffffffffull,
        0xc090000000000000ull, 0x7fefffffffffffffull, 0xffefffffffffffffull,
        0xbc90000000000000ull, 0xbc8fffffffffffffull};
    const unsigned short controls[] = {0x027f, 0x007f, 0x037f, 0x0e7f,
                                       0x067f};
    const unsigned csrs[] = {0x1f80u, 0x7f80u, 0x3f80u};
    const unsigned total = sizeof values / sizeof values[0] +
                           sizeof specials / sizeof specials[0];
    int bad = 0;
    unsigned index = 0;
    for (unsigned short control : controls) {
        for (unsigned csr : csrs) {
            for (unsigned k = 0; k < total; ++k, ++index) {
                unsigned long long bits;
                if (k < sizeof values / sizeof values[0]) {
                    memcpy(&bits, &values[k], 8);
                } else {
                    bits = specials[k - sizeof values / sizeof values[0]];
                }
                LoadControl(control);
                _mm_setcsr(csr);
                const long double theirs = CallOriginalExp(bits);
                unsigned short theirStatus;
                __asm__ volatile("fnstsw %0" : "=m"(theirStatus));
                const unsigned theirCsr = _mm_getcsr() & 0x3fu;
                LoadControl(control);
                _mm_setcsr(csr);
                double input;
                memcpy(&input, &bits, sizeof input);
                const long double ours = nfs::math::ExponentialSse2(input);
                unsigned short ourStatus;
                __asm__ volatile("fnstsw %0" : "=m"(ourStatus));
                const unsigned ourCsr = _mm_getcsr() & 0x3fu;
                _mm_setcsr(savedCsr);
                LoadControl(0x027f);
                char label[96];
                snprintf(label, sizeof label, "exp cw %04x csr %04x %016llx",
                         control, csr, bits);
                bad += nfs::diff::CompareWideOne(label, index, ours, theirs);
                bad += nfs::diff::CompareWords(label, &ourCsr, &theirCsr, 4);
                const unsigned short ourX87 = ourStatus & 0x3fu;
                const unsigned short theirX87 = theirStatus & 0x3fu;
                bad += nfs::diff::CompareWords(label, &ourX87, &theirX87, 2);
            }
        }
    }
    Global<void*>(0x00906cd0u) = savedHook;
    return bad;
}

// ------------------------------------------------------------ spell

using SpellFn = void NFS_THISCALL(int*, char*, unsigned, unsigned);

int SpellCase() {
    SpellFn* const theirs = nfs::OriginalAt<SpellFn>(0x0065c810);
    const int counts[] = {0, 1, -1, 4000, 3999, 4001, 123457, -123457,
                          2000, 2001, 1999, 0x7fffffff, 360000000,
                          -360000000, 86399999, 6000};
    const float scales[] = {1.0f, 0.1f, 0.3f, 0.7f, 2.5f, 1.0f / 30.0f,
                            1.0f / 60.0f, 0.01f, 100.0f, 3.0f};
    const unsigned flags[] = {0, 1, 2, 4, 8, 0x10, 0x15, 0x0e};
    const unsigned short controls[] = {0x007f, 0x027f, 0x037f};
    int bad = 0;
    unsigned index = 0;
    for (unsigned short control : controls) {
        for (int count : counts) {
            for (float scale : scales) {
                for (unsigned flag : flags) {
                    unsigned scaleBits;
                    memcpy(&scaleBits, &scale, 4);
                    char ourText[64];
                    char theirText[64];
                    memset(ourText, 0xcd, sizeof ourText);
                    memset(theirText, 0xcd, sizeof theirText);
                    int ourCount = count;
                    int theirCount = count;
                    LoadControl(control);
                    theirs(&theirCount, theirText, scaleBits, flag);
                    LoadControl(control);
                    nfs::math::SpellSnapped_65c810(&ourCount, ourText,
                                                   scaleBits, flag);
                    LoadControl(0x027f);
                    char label[96];
                    snprintf(label, sizeof label,
                             "spell cw %04x [%u] %d %g %x", control, index,
                             count, static_cast<double>(scale), flag);
                    bad += nfs::diff::CompareWords(label, ourText, theirText,
                                                   sizeof ourText);
                    bad += nfs::diff::CompareWords(label, &ourCount,
                                                   &theirCount, 4);
                    ++index;
                }
            }
        }
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x007c9880, "RoundUp_7c9880", RoundUpCase);
NFS_DIFF_CASE(0x007c99d0, "RoundDown_7c99d0", RoundDownCase);
NFS_DIFF_CASE(0x0086068e, "ExpSse2_86068e", ExpCase);
NFS_DIFF_CASE(0x0065c810, "SpellSnapped_65c810", SpellCase);
