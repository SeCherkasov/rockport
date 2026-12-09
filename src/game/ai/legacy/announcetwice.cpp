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

// The message is taken only when the field matches, and the object the handler
// wants starts eight bytes in front of ours.
template <unsigned Field, unsigned Target>
bool NFS_THISCALL AcceptIfField(void* self, unsigned key, void* arg) {
    if (At<unsigned>(self, Field) != key) {
        return false;
    }
    CodeAt<void NFS_THISCALL(void*, void*)>(Target)(
        static_cast<unsigned char*>(self) - 8, arg);
    return true;
}

}  // namespace nfs::shape5

namespace {

NFS_BIND_CODE(0x00439cd0, nfs::shape5::AcceptIfField<0x54u, 0x439bb0u>);
NFS_DIAGNOSTIC_CODE(0x00439cd0, nfs::shape5::AcceptIfField<0x54u, 0x439bb0u>);

}  // namespace
