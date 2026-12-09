#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"

// AIPerpVehicle_Set911CallTime, zAI.obj.

namespace nfs::ai {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

}  // namespace

// 0x00408FC0. The held float at +0x68 is replaced when the argument stands
// strictly above it. The original moves the argument's bits with `mov`, not
// through the coprocessor, so the write goes through StoreWord -- and that is
// also what keeps the read above it from being reordered past the write.
//
// The other branch writes the held value back over itself (`fstp [ecx+0x68]`
// over the value `fcomp` left on the stack). For a float already in memory that
// is the same four bytes, and it is not written here.
void NFS_THISCALL AIPerpVehicle_Set911CallTime(void* self, float value) {
    if (value > At<float>(self, 0x68)) {
        ::nfs::StoreWord(self, 0x68, value);
    }
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00408fc0, nfs::ai::AIPerpVehicle_Set911CallTime);
NFS_DIAGNOSTIC_CODE(0x00408fc0, nfs::ai::AIPerpVehicle_Set911CallTime);
