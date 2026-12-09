#include "game/net/sessions/runtime_storage.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {

namespace detail {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) +
                                       offset);
}

}  // namespace detail

// ---------------------------------------------------------- accessors ----

// 0x0083E390. The word at +0x18 of the argument. Plain ret, one stack
// argument: cdecl.
int Field18_83e390(const void* self) {
    return detail::At<unsigned>(self, 0x18);
}

// 0x0078EBA0. Either counter above zero answers one. Both are read signed.
unsigned AnyPending_78eba0() {
    if (detail::Global<const int>(NFS_AT_INT(bss_009B41FC)) > 0) {
        return 1u;
    }
    if (detail::Global<const int>(NFS_AT_INT(networkSessionPumpState)) > 0) {
        return 1u;
    }
    return 0u;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0083e390, nfs::net::Field18_83e390);
NFS_DIAGNOSTIC_CODE(0x0083e390, nfs::net::Field18_83e390);
NFS_BIND_CODE(0x0078eba0, nfs::net::AnyPending_78eba0);
NFS_DIAGNOSTIC_CODE(0x0078eba0, nfs::net::AnyPending_78eba0);

// 0x008367F0 and 0x00444E40 are bare jmp's onto 0x0083E390 and 0x00444DC0.
// Their relays in msvc/relay.cpp are declared thiscall with the object in
// ecx and nothing on the stack, while the targets are cdecl taking one and
// THREE stack arguments: the bare jmp let the caller's stack through
// untouched, but a relay that calls the target by name builds a frame and
// hands it ecx instead of what the caller pushed. So the implementation is
// registered straight onto the relay's address and the relay goes away --
// the same move batch 13 made for 0x00836850 and 0x00401B70.
NFS_BIND_CODE(0x008367f0, nfs::net::Field18_83e390);
NFS_DIAGNOSTIC_CODE(0x008367f0, nfs::net::Field18_83e390);
