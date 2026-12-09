#include <stdio.h>
#include <string.h>
#include <xmmintrin.h>

#include "case.h"
#include "twin.h"

// SSE2 power kernel at 0x007CE719. The retail side receives two raw doubles
// on the stack. The typed side borrows slots initialized from the same bits,
// without loading the arguments into the x87 stack in the fixture.
//
// Сверяется всё, что видно снаружи: ответ в st(0) целиком (десять байт),
// флаги MXCSR (0x3F), флаги слова состояния x87 (0x3F), и запись, которую
// отчёт 0x007D7CB0 отдаёт крючку 0x00906CD0: вид, имя функции, оба
// аргумента и ответ, с числом вызовов. Крючок подменён своим: он копирует
// запись и говорит «обработано», так что errno не трогается. Код 0x1A
// (pow(0, 0)) крючка не зовёт — запись остаётся заливкой у обеих сторон.
//
// Входы: сетка особых значений на сетке особых показателей (оба нуля,
// обе бесконечности, тихий и сигнальный NaN, денормали с нулевым и
// ненулевым младшим словом, границы нормали, отрицательные основания с
// целыми чётными, нечётными и дробными показателями, огромные целые
// показатели, пороги переполнения и антипереполнения, основание рядом с
// единицей при огромном показателе -- ветвь 0x007CF1C1, возвращающаяся в
// 0x007CE8E8), затем неудобные десятичные доли и псевдослучайные пары. Всё
// при четырёх режимах округления MXCSR.

namespace nfs::math {
double PowerSse2(const double& base, const double& exponent);
}  // namespace nfs::math

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

unsigned char g_record[0x20];
int g_reports;

int CaptureHook(unsigned char* record) {
    memcpy(g_record, record, sizeof g_record);
    ++g_reports;
    return 1;
}

void LoadControl(unsigned short control) {
    __asm__ volatile("fnclex\n\tfldcw %0" : : "m"(control));
}

// Слова аргументов в порядке x.lo, x.hi, y.lo, y.hi.
unsigned g_words[4];

long double CallPow(unsigned target) {
    long double answer;
    __asm__ volatile("push 12(%1)\n\t"
                     "push 8(%1)\n\t"
                     "push 4(%1)\n\t"
                     "push (%1)\n\t"
                     "call *%2\n\t"
                     "add $16, %%esp"
                     : "=t"(answer)
                     : "r"(g_words), "r"(target)
                     : "eax", "ecx", "edx", "memory", "cc", "xmm0", "xmm1",
                       "xmm2", "xmm3", "xmm4", "xmm5", "xmm6", "xmm7");
    return answer;
}

unsigned long long BitsOf(double value) {
    unsigned long long bits;
    memcpy(&bits, &value, 8);
    return bits;
}

const unsigned long long kBases[] = {
    0x0000000000000000ull,  // +0
    0x8000000000000000ull,  // -0
    0x7ff0000000000000ull,  // +Inf
    0xfff0000000000000ull,  // -Inf
    0x7ff8000000000000ull,  // QNaN
    0xfff8000000000000ull,  // -QNaN
    0x7ff0000000000001ull,  // SNaN
    0xfff4000000000000ull,  // -SNaN
    0x0000000000000001ull,  // наименьшая денормаль
    0x8000000000000001ull,
    0x000fffffffffffffull,  // наибольшая денормаль
    0x800fffffffffffffull,
    0x0008000000000000ull,  // денормаль с нулевым младшим словом
    0x8008000000000000ull,
    0x0000000100000000ull,
    0x0010000000000000ull,  // наименьшая нормаль (верх 0x0010)
    0x8010000000000000ull,
    0x001fffffffffffffull,
    0x3ff0000000000000ull,  // 1
    0xbff0000000000000ull,  // -1
    0x3ff0000000000001ull,  // 1 + ulp
    0x3fefffffffffffffull,  // 1 - ulp
    0xbff0000000000001ull,
    0x3ff0000000100000ull,
    0x3fefffffff000000ull,
    0x4000000000000000ull,  // 2
    0xc000000000000000ull,  // -2
    0x3fe0000000000000ull,  // 0.5
    0xbfe0000000000000ull,
    0x4008000000000000ull,  // 3
    0xc008000000000000ull,
    0x4005bf0a8b145769ull,  // e
    0x7fefffffffffffffull,  // наибольшее
    0xffefffffffffffffull,
    0x7fe0000000000000ull,
    0x0020000000000000ull,
    0x4024000000000000ull,  // 10
    0xc024000000000000ull,
    0x3fb999999999999aull,  // 0.1
    0xbfb999999999999aull,
    0x7e37e43c8800759cull,  // 1e300
    0x01a56e1fc2f8f359ull,  // 1e-300
    0x3ff00000000fffffull,
    0x3fefe00000000000ull,  // старшие биты мантиссы 0xFE: строка 0x100
    0x3ff0ff0000000000ull,
    0x3ff7f00000000000ull,
    0x3ff8000000000000ull,
};

const unsigned long long kExponents[] = {
    0x0000000000000000ull,  // +0
    0x8000000000000000ull,  // -0
    0x7ff0000000000000ull,  // +Inf
    0xfff0000000000000ull,  // -Inf
    0x7ff8000000000000ull,  // QNaN
    0x7ff0000000000001ull,  // SNaN
    0xfff8000000000001ull,
    0x0000000000000001ull,  // денормаль
    0x800fffffffffffffull,
    0x3ff0000000000000ull,  // 1
    0xbff0000000000000ull,  // -1
    0x4000000000000000ull,  // 2
    0xc000000000000000ull,  // -2
    0x4008000000000000ull,  // 3
    0xc008000000000000ull,  // -3
    0x3fe0000000000000ull,  // 0.5
    0xbfe0000000000000ull,
    0x3ff8000000000000ull,  // 1.5
    0xbff8000000000000ull,
    0x4330000000000000ull,  // 2^52
    0x4330000000000001ull,  // 2^52 + 1 (нечётное)
    0x4340000000000000ull,  // 2^53
    0x4340000000000001ull,  // 2^53 + 2
    0x43b0000000000000ull,  // 2^60
    0xc330000000000001ull,
    0x4034000000000000ull,  // 20
    0x4035000000000000ull,  // 21
    0x408ff80000000000ull,  // 1023
    0x4090000000000000ull,  // 1024
    0x408fffffffffffffull,
    0xc08ff00000000000ull,  // -1022
    0xc090c80000000000ull,  // -1074
    0xc090cc0000000000ull,  // -1075
    0xc090ca0000000000ull,  // -1074.5
    0x4091300000000000ull,  // 1100
    0xc091300000000000ull,  // -1100
    0x7e37e43c8800759cull,  // 1e300
    0xfe37e43c8800759cull,
    0x01a56e1fc2f8f359ull,  // 1e-300
    0x3fb999999999999aull,  // 0.1
    0x3fd3333333333333ull,  // 0.3
    0x3fd5555555555555ull,  // 1/3
    0x3fe6666666666666ull,  // 0.7
    0x4004000000000000ull,  // 2.5
    0x401c000000000000ull,  // 7
    0x3ddb7cdfd9d7bdbbull,  // 1e-10
    0x4202a05f20000000ull,  // 1e10
    0xc202a05f20000000ull,
    0x3c90000000000000ull,
    0x3cb0000000000000ull,
    0x40c0000000000000ull,  // 8192
    0xc0c0000000000000ull,
    0x40f86a0000000000ull,  // 100000
    0xc0f86a0000000000ull,
};

const double kDecimals[] = {
    0.3,    1.7,     2.2,     9.81,    0.001,  123.456, 65535.999,
    0.9999, 1.0001,  3.14159, 2.71828, 1e-5,   1e5,     0.0625,
    7.77,   0.123456, 42.0,   1e-8,    1e8,    0.5000001,
};

const double kPowers[] = {
    0.3,  -0.3, 1.7,  -1.7, 2.2,  0.45, 0.75, -0.75, 1.1, 10.5, -10.5,
    3.3,  1e-3, -1e-3, 33.3, -33.3, 150.25, -150.25, 0.5000001, 2.0000001,
};

const unsigned kCsrs[] = {0x1f80u, 0x3f80u, 0x5f80u, 0x7f80u};

__attribute__((target("sse"))) int RunOne(unsigned long long x,
                                          unsigned long long y,
                                          unsigned csr, unsigned index) {
    g_words[0] = static_cast<unsigned>(x);
    g_words[1] = static_cast<unsigned>(x >> 32);
    g_words[2] = static_cast<unsigned>(y);
    g_words[3] = static_cast<unsigned>(y >> 32);

    memset(g_record, 0xcd, sizeof g_record);
    g_reports = 0;
    LoadControl(0x027f);
    _mm_setcsr(csr);
    const long double theirs = CallPow(0x007ce719u);
    unsigned short theirStatus;
    __asm__ volatile("fnstsw %0" : "=m"(theirStatus));
    const unsigned theirCsr = _mm_getcsr() & 0x3fu;
    unsigned char theirRecord[sizeof g_record];
    memcpy(theirRecord, g_record, sizeof g_record);
    const int theirReports = g_reports;

    memset(g_record, 0xcd, sizeof g_record);
    g_reports = 0;
    LoadControl(0x027f);
    _mm_setcsr(csr);
    double base;
    double exponent;
    memcpy(&base, &x, sizeof base);
    memcpy(&exponent, &y, sizeof exponent);
    const long double ours = nfs::math::PowerSse2(base, exponent);
    unsigned short ourStatus;
    __asm__ volatile("fnstsw %0" : "=m"(ourStatus));
    const unsigned ourCsr = _mm_getcsr() & 0x3fu;

    _mm_setcsr(0x1f80u);
    LoadControl(0x027f);

    char label[96];
    snprintf(label, sizeof label, "pow csr %04x %016llx ^ %016llx", csr, x,
             y);
    int bad = nfs::diff::CompareWideOne(label, index, ours, theirs);
    bad += nfs::diff::CompareWords(label, &ourCsr, &theirCsr, 4);
    const unsigned short ourX87 = ourStatus & 0x3fu;
    const unsigned short theirX87 = theirStatus & 0x3fu;
    bad += nfs::diff::CompareWords(label, &ourX87, &theirX87, 2);
    bad += nfs::diff::CompareWords(label, &g_reports, &theirReports, 4);
    bad += nfs::diff::CompareWords(label, g_record, theirRecord,
                                   sizeof g_record);
    return bad;
}

int PowCase() {
    void* const savedHook = Global<void*>(0x00906cd0u);
    Global<void*>(0x00906cd0u) = reinterpret_cast<void*>(&CaptureHook);
    int bad = 0;
    unsigned index = 0;
    for (unsigned csr : kCsrs) {
        for (unsigned long long x : kBases) {
            for (unsigned long long y : kExponents) {
                bad += RunOne(x, y, csr, index++);
            }
            for (double y : kPowers) {
                bad += RunOne(x, BitsOf(y), csr, index++);
            }
        }
        for (double x : kDecimals) {
            for (unsigned long long y : kExponents) {
                bad += RunOne(BitsOf(x), y, csr, index++);
                bad += RunOne(BitsOf(-x), y, csr, index++);
            }
            for (double y : kPowers) {
                bad += RunOne(BitsOf(x), BitsOf(y), csr, index++);
                bad += RunOne(BitsOf(-x), BitsOf(y), csr, index++);
            }
        }
        // Псевдослучайные пары: основание в (0, 2^k), показатель в
        // (-2^j, 2^j), и сырые слова целиком.
        unsigned seed = 0x12345678u ^ csr;
        for (unsigned k = 0; k < 4000; ++k) {
            seed = seed * 1664525u + 1013904223u;
            const unsigned a = seed;
            seed = seed * 1664525u + 1013904223u;
            const unsigned b = seed;
            seed = seed * 1664525u + 1013904223u;
            const unsigned c = seed;
            unsigned long long x;
            unsigned long long y;
            if ((k & 3) == 3) {
                x = (static_cast<unsigned long long>(a) << 32) | b;
                y = (static_cast<unsigned long long>(c) << 32) | (a ^ c);
            } else {
                const double base = static_cast<double>(a) /
                                    4294967296.0 *
                                    static_cast<double>(1u << (b % 24));
                const double power =
                    (static_cast<double>(c) / 2147483648.0 - 1.0) *
                    static_cast<double>(1u << ((b >> 8) % 11));
                x = BitsOf(base);
                y = BitsOf(power);
            }
            bad += RunOne(x, y, csr, index++);
        }
    }
    Global<void*>(0x00906cd0u) = savedHook;
    printf("  pow: разборов %u\n", index);
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x007ce719, "PowSse2_7ce719", PowCase);
