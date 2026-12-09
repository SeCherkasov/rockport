#include <windows.h>
#include <xmmintrin.h>

#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <iterator>

#include "image.h"
#include "resample_direct_body.h"

// Исполняет готовое direct-тело и оригинал на одинаковых входах. Регрессия
// прямых scratch-меток: чтения F0/928 раньше записей F8/FC/92C давали старые
// samples 6/7. Сравниваются IEEE биты выхода, guards, scratch и позиция.
namespace {
using Resample = void(int, const float*, float*, int*, unsigned*, int, unsigned);
struct Result {
    alignas(16) unsigned output[128];
    unsigned scratch[0x50 / 4];
    int index;
    unsigned phase;
};
alignas(16) float input[512];
unsigned seed;
unsigned Next() {
    seed = seed * 1103515245u + 12345u;
    return seed >> 8;
}
float FloatOf(unsigned bits) {
    float value;
    memcpy(&value, &bits, sizeof value);
    return value;
}
void Fill(unsigned pattern) {
    const unsigned special[] = {0x80000000u, 1u, 0x007fffffu, 0x7f000000u,
                                0xff000000u, 0x3dcccccdu, 0x00800000u, 0x3f800001u};
    seed = 1;
    for (unsigned i = 0; i < 512; ++i) {
        if (pattern == 0) input[i] = float(i) * .1f - 3.3f;
        else if (pattern == 1) input[i] = float(int(Next() % 20001) - 10000) * .0007f;
        else input[i] = (i & 1) ? FloatOf(special[(i >> 1) & 7]) : float(i) * -.3f;
    }
}
void Run(unsigned address, unsigned scratchAddress, Result& result, int count, unsigned start,
         int whole, unsigned fraction, unsigned short cw, unsigned mxcsr) {
    memset(&result, 0x5a, sizeof result);
    result.index = 3;
    result.phase = start;
    memset(reinterpret_cast<void*>(scratchAddress), 0xa5, 0x50);
    __asm__ volatile("fninit; fldcw %0" : : "m"(cw));
    _mm_setcsr(mxcsr);
    reinterpret_cast<Resample*>(address)(count, input + 8,
        reinterpret_cast<float*>(result.output), &result.index, &result.phase,
        whole, fraction);
    __asm__ volatile("emms");
    memcpy(result.scratch, reinterpret_cast<void*>(scratchAddress), 0x50);
}
}  // namespace

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    if (const char* why = nfs::diff::MapImage(argv[1])) { puts(why); return 2; }
    if (const char* why = nfs::diff::InstallDirectSpans(kDirectSpans, std::size(kDirectSpans))) {
        puts(why); return 2;
    }
    printf("Direct view SHA256 %s\n", kDirectViewHash);
    struct Rate { int whole; unsigned fraction, start; };
    const Rate rates[] = {{0, 0x80000000u, 1}, {1, 0x12345679u, 0xfffffffeu},
        {0, 0x3ffffffdu, 0x7fffffffu}, {2, 0xfedcba99u, 0x40000001u}, {1, 0, 0}};
    const int counts[] = {0, 1, 3, 4, 5, 7, 8, 13, 16, 17, 32, 45, 64};
    Result original, direct;
    unsigned cases = 0, bad = 0;
    for (unsigned short cw : {0x027fu, 0x037fu}) {
        for (unsigned mxcsr : {0x1f80u, 0x3f80u, 0x5f80u, 0x7f80u}) {
            for (unsigned pattern = 0; pattern < 3; ++pattern) {
                for (const Rate& rate : rates) {
                    for (int count : counts) {
                        Fill(pattern);
                        Run(0x00827860u, 0x0090c8e0u, original, count, rate.start,
                            rate.whole, rate.fraction, cw, mxcsr);
                        Run(kDirectAddress, kDirectScratchAddress, direct, count, rate.start,
                            rate.whole, rate.fraction, cw, mxcsr);
                        ++cases;
                        if (memcmp(&original, &direct, sizeof original) == 0) continue;
                        ++bad;
                        if (bad > 3) continue;
                        unsigned offset = 0;
                        while (reinterpret_cast<unsigned char*>(&original)[offset] ==
                               reinterpret_cast<unsigned char*>(&direct)[offset]) ++offset;
                        unsigned before, after;
                        memcpy(&before, reinterpret_cast<unsigned char*>(&original) + (offset & ~3u), 4);
                        memcpy(&after, reinterpret_cast<unsigned char*>(&direct) + (offset & ~3u), 4);
                        printf("CW=%04x MXCSR=%04x узор=%u count=%d whole=%d fraction=%08x start=%08x: "
                               "первое слово +%u original=%08x direct=%08x; index=%d/%d phase=%08x/%08x\n",
                            cw, mxcsr, pattern, count, rate.whole, rate.fraction,
                            rate.start, offset & ~3u, before, after, original.index,
                            direct.index, original.phase, direct.phase);
                    }
                }
            }
        }
    }
    printf("Resample_827860: разборов=%u расхождений=%u\n", cases, bad);
    return bad ? 1 : 0;
}
