#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/field.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// ScaleToInteger, zFEng.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x005B44C0, 70 bytes. The float at +0xA4 times the one at 0x00899DD8,
// kept wide on the register stack, is truncated by the CRT's _ftol
// (0x007C4B80, value in st(0), answer in edx:eax) into the word at +0xB8;
// the three words before it are copied out and back unchanged. The
// answer stays in eax. No direct callers. cdecl, bare `ret`.
int ScaleToInteger_5b44c0(void* object) {
    int low;
    void (*const target)() = ::nfs::math::LoadX87TruncationEntry();
    __asm__ volatile("flds %1\n\t"
                     "fmuls %2\n\t"
                     "call *%3"
                     : "=a"(low)
                     : "m"(At<float>(object, 0xa4)),
                       "m"(NFS_OBJ(sharedUnsignedByteMaximum)), "r"(target)
                     : "edx", "ecx", "cc", "memory", "st", "st(1)", "st(2)",
                       "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    At<int>(object, 0xb8) = low;
    return low;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005b44c0, nfs::frontend::ScaleToInteger_5b44c0);
NFS_DIAGNOSTIC_CODE(0x005b44c0, nfs::frontend::ScaleToInteger_5b44c0);
