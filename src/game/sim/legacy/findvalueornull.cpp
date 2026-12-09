#include "game/sim/interface_registry.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

namespace nfs::shape16 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// A value looked up under a fixed key in the map hanging off the argument, and
// nothing at all when there is no argument. The key is the address of a
// function that returns its own address -- MSVC's identity token for a type.
template <unsigned Key>
void* FindValueOrNull(void* owner) {
    if (owner == nullptr) {
        return nullptr;
    }
    return static_cast<::nfs::sim::InterfaceRegistry*>(At<void*>(owner, 4))->Find(CodeAddress(Key));
}

}  // namespace nfs::shape16

namespace {

NFS_BIND_CODE(0x006f00c0, nfs::shape16::FindValueOrNull<0x4028f0u>);
NFS_DIAGNOSTIC_CODE(0x006f00c0, nfs::shape16::FindValueOrNull<0x4028f0u>);

}  // namespace
