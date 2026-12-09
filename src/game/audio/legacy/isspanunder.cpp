#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

// IsSpanUnder, zSpeech.obj.

namespace nfs::sweep03 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) + offset);
}

}  // namespace

// 0x00702380: magic-multiply division by 44, truncating, verified earlier
// against 0x2e8ba2e9 / sar 3 + sign fix.
//
// Two more copies divide by other widths and are the same body otherwise:
// 0x00658900 by 36 (0x38e38e39, sar 3) and 0x006A4F30 by 40 (0x66666667,
// sar 4). The divisor is what the element width is, so it is the parameter.
template <int Stride>
bool NFS_THISCALL IsSpanUnder(void* self) {
    int f4 = At<int>(self, 4);
    if (f4 == 0) return true;
    int diff = At<int>(self, 8) - f4;
    return diff / Stride == 0;
}

}  // namespace nfs::sweep03

NFS_BIND_CODE(0x00702380, nfs::sweep03::IsSpanUnder<44>);
NFS_DIAGNOSTIC_CODE(0x00702380, nfs::sweep03::IsSpanUnder<44>);
