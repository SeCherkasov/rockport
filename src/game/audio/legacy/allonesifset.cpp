#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

namespace nfs::shape5 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// One reference is let go. The count is written back before the test, and the
// answer is the count itself while it is still positive.
template <unsigned Field, unsigned Slot>
unsigned NFS_THISCALL ReleaseRef(void* self) {
    int left = At<int>(self, Field) - 1;
    At<int>(self, Field) = left;
    if (left > 0) {
        return static_cast<unsigned>(left);
    }
    void** vtable = *reinterpret_cast<void***>(self);
    reinterpret_cast<void (NFS_THISCALL *)(void*, unsigned)>(
        vtable[Slot / 4])(self, 1u);
    return 0u;
}

// The field is written and the object is handed on with nothing else. The call
// takes no stack argument of its own, which is why nothing is taken off after.
template <unsigned Field, unsigned Target>
unsigned NFS_THISCALL SetThenCall(void* self, void* value) {
    At<void*>(self, Field) = value;
    return CodeAt<unsigned NFS_THISCALL(void*)>(Target)(self);
}

// All ones when the argument is anything at all, and zero when it is not. The
// original spells it `neg`/`sbb`, which is the same.
inline int NFS_STDCALL AllOnesIfSet(unsigned value) {
    return value != 0 ? -1 : 0;
}

}  // namespace nfs::shape5

namespace {

NFS_BIND_CODE(0x004a58b0, nfs::shape5::SetThenCall<0xcu, 0x4a57f0u>);
NFS_DIAGNOSTIC_CODE(0x004a58b0, nfs::shape5::SetThenCall<0xcu, 0x4a57f0u>);
NFS_BIND_CODE(0x004dd9c0, nfs::shape5::AllOnesIfSet);
NFS_DIAGNOSTIC_CODE(0x004dd9c0, nfs::shape5::AllOnesIfSet);
NFS_BIND_CODE(0x004dde70, nfs::shape5::AllOnesIfSet);
NFS_DIAGNOSTIC_CODE(0x004dde70, nfs::shape5::AllOnesIfSet);
NFS_BIND_CODE(0x004df050, nfs::shape5::AllOnesIfSet);
NFS_DIAGNOSTIC_CODE(0x004df050, nfs::shape5::AllOnesIfSet);
NFS_BIND_CODE(0x004e0c30, nfs::shape5::AllOnesIfSet);
NFS_DIAGNOSTIC_CODE(0x004e0c30, nfs::shape5::AllOnesIfSet);

}  // namespace
