#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



// ComputeAndStore, zWorld2.obj.

namespace nfs::sweep04 {

namespace {
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const unsigned char*>(self) + offset);
}

}  // namespace

// 0x00780960. Computes two element counts from self[4]/self[8] and the
// argument (signed /10 of the byte differences, same magic-multiply idiom as
// 0x0077C6E0), calls 0x0077DA30 to do the real work, then writes
// self[4] + count2*40 through the output pointer. count2 is only computed
// when self[4] is non-zero and the first count was itself non-zero,
// matching the original's fallthrough exactly.
void NFS_THISCALL ComputeAndStore_780960(void* self, void** out, unsigned b,
                                          unsigned c) {
    unsigned const begin = At<unsigned>(self, 0x4u);
    int count1 = 0;
    if (begin != 0u) {
        unsigned const end = At<unsigned>(self, 0x8u);
        count1 = static_cast<int>(end - begin) / 10;
    }
    int count2 = 0;
    if (begin != 0u && count1 != 0) {
        count2 = static_cast<int>(b - begin) / 10;
    }
    using OtherFn = void NFS_THISCALL(void*, unsigned, unsigned, unsigned);
    ::nfs::CodeAt<OtherFn>(0x0077da30u)(self, b, 1u, c);
    unsigned const begin_after = At<unsigned>(self, 0x4u);
    *out = reinterpret_cast<void*>(begin_after + static_cast<unsigned>(count2) * 40u);
}

}  // namespace nfs::sweep04

NFS_BIND_CODE(0x00780960, nfs::sweep04::ComputeAndStore_780960);
NFS_DIAGNOSTIC_CODE(0x00780960, nfs::sweep04::ComputeAndStore_780960);
