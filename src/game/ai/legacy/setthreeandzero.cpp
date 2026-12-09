#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"

// SetThreeAndZero, zAI.obj.

namespace nfs::ai {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

}  // namespace

// 0x004041A0. Four fields from three arguments, the second of them a zero the
// caller never supplies.
void* NFS_THISCALL SetThreeAndZero(void* self, unsigned first, unsigned second,
                                   unsigned third) {
    At<unsigned>(self, 0x0) = first;
    At<unsigned>(self, 0x4) = 0u;
    At<unsigned>(self, 0x8) = second;
    At<unsigned>(self, 0xc) = third;
    return self;
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x004041a0, nfs::ai::SetThreeAndZero);
NFS_DIAGNOSTIC_CODE(0x004041a0, nfs::ai::SetThreeAndZero);
