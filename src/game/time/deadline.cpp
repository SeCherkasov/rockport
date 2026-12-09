#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::time {
unsigned TickCount();
}  // namespace nfs::time



// Arming a deadline from the tick count, the object and switch handed in
// registers.

namespace nfs::time {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x0084BCB0 -- the tick count (time/tick.cpp), cdecl, no words.
using Arm83ced0TickFn = unsigned();

// 0x0083CED0, 36 bytes. With the switch equal to 1 the deadline at +0x1C
// becomes now (0x0084BCB0) plus the interval at +0x18, and 1 when that sum
// is 0, so an armed deadline is never zero; with any other switch the
// deadline is cleared. Object in esi, switch in eax, both read before any
// write; nothing on the stack, cdecl, bare `ret`; no call site or
// reference remains in the image, so no answer is carried. Neighbours in
// net/transport.cpp (0x0083CEA0, 0x0083CF00).
void ArmBody_83ced0(void* self, int on) {
    if (on != 1) {
        At<unsigned>(self, 0x1c) = 0;
        return;
    }
    const unsigned deadline =
        ::nfs::Named<Arm83ced0TickFn>(&::nfs::time::TickCount)() + At<unsigned>(self, 0x18);
    At<unsigned>(self, 0x1c) = deadline;
    if (deadline == 0) {
        At<unsigned>(self, 0x1c) = 1;
    }
}

}  // namespace

NFS_TAKE_ESI_EAX_CDECL_R(0, void, Arm_83ced0,
                         ([[maybe_unused]] void* self,
                          [[maybe_unused]] int on),
                         ArmBody_83ced0)

}  // namespace nfs::time

NFS_BIND_CODE(0x0083ced0, nfs::time::Arm_83ced0);
NFS_DIAGNOSTIC_CODE(0x0083ced0, nfs::time::Arm_83ced0);
