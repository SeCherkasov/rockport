#include "core/hook.h"

// Two handlers from the table of integer opcode handlers at 0x0090BC60
// (see audio/intopcodes.cpp for the rest of that table). Nothing calls
// either one directly: the table words at 0x0090BC94 and 0x0090BCCC are
// the only references. Both are cdecl with one stack word and a bare
// `ret`.
//
// Each builds a product on the x87 stack, spills it once through a float
// (`fstp dword; fld dword`), and rounds it with `fistp` under whatever
// rounding mode is current -- not truncation, which a C++ cast would do.

namespace nfs::audio {
namespace {
template <class T>
inline T& At(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// `fld dword; fistp dword` on the spilled float: rounding in the current
// mode, the value left in memory by the original's `fstp` read back.
inline int RoundInCurrentMode(float value) {
    int result;
    __asm__ volatile("fistpl %0" : "=m"(result) : "t"(value) : "st");
    return result;
}
}  // namespace

// 0x00819F0B, 47 bytes. A counted product: the length byte at +0x00, the
// first integer at +0x08 (`fild`), then n-1 further integers from +0x0C
// upwards (`fimul`, a count-down loop entered only when n > 1), scaled by
// the float at +0x04 (`fmul`), spilled to a float and rounded.
int ScaleProduct_819f0b(void* operands) {
    int count = At<unsigned char>(operands, 0x00);
    long double product = static_cast<long double>(At<int>(operands, 0x08));
    if (count > 1) {
        const int* factor = &At<int>(operands, 0x0c);
        --count;
        do {
            product *= static_cast<long double>(*factor);
            ++factor;
        } while (--count != 0);
    }
    product *= static_cast<long double>(At<float>(operands, 0x04));
    volatile float spilled = static_cast<float>(product);
    return RoundInCurrentMode(spilled);
}

// 0x00819F3A, 29 bytes. The integer at +0x08 times the integer at +0x04
// (`fild; fimul`), times the float at +0x00 (`fmul`), spilled to a float
// and rounded.
int ScaleTriple_819f3a(void* operands) {
    long double product = static_cast<long double>(At<int>(operands, 0x08)) *
                          static_cast<long double>(At<int>(operands, 0x04));
    product *= static_cast<long double>(At<float>(operands, 0x00));
    volatile float spilled = static_cast<float>(product);
    return RoundInCurrentMode(spilled);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00819f0b, nfs::audio::ScaleProduct_819f0b);
NFS_DIAGNOSTIC_CODE(0x00819f0b, nfs::audio::ScaleProduct_819f0b);
NFS_BIND_CODE(0x00819f3a, nfs::audio::ScaleTriple_819f3a);
NFS_DIAGNOSTIC_CODE(0x00819f3a, nfs::audio::ScaleTriple_819f3a);
