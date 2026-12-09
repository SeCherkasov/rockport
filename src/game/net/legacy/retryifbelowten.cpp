#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

namespace nfs::shape10 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// The object is asked a number through its own table, and a number below ten is
// reported and cleared before the object is asked again through a second slot.
// The second ask is a tail jump in the original, so it is the one whose answer
// comes out.
template <unsigned First, unsigned Target, unsigned Flag, unsigned Second>
unsigned NFS_THISCALL RetryIfBelowTen(void* self) {
    void** vtable = *reinterpret_cast<void***>(self);
    unsigned answer = reinterpret_cast<unsigned (NFS_THISCALL *)(void*)>(
        vtable[First / 4])(self);
    if (static_cast<int>(answer) >= 10) {
        return answer;
    }
    CodeAt<void(void*, unsigned)>(Target)(At<void*>(self, 4), answer);
    At<unsigned char>(self, Flag) = 0u;
    vtable = *reinterpret_cast<void***>(self);
    return reinterpret_cast<unsigned (NFS_THISCALL *)(void*)>(
        vtable[Second / 4])(self);
}

}  // namespace nfs::shape10

namespace {

NFS_BIND_CODE(0x0078d400, nfs::shape10::RetryIfBelowTen<0x18u, 0x842cf0u, 0xf0u, 0x2cu>);
NFS_DIAGNOSTIC_CODE(0x0078d400, nfs::shape10::RetryIfBelowTen<0x18u, 0x842cf0u, 0xf0u, 0x2cu>);
NFS_BIND_CODE(0x0078d600, nfs::shape10::RetryIfBelowTen<0x28u, 0x842cf0u, 0xf0u, 0x3cu>);
NFS_DIAGNOSTIC_CODE(0x0078d600, nfs::shape10::RetryIfBelowTen<0x28u, 0x842cf0u, 0xf0u, 0x3cu>);

}  // namespace
