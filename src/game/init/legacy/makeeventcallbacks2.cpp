#include "game/message/events/arena_storage.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::message {
}  // namespace nfs::message



// One more MakeEvent callback of the shape in init/makeeventcallbacks.cpp.

namespace nfs::init {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00623060: the event constructor, thiscall, `ret 0x8`, `this` back.
using Overlay62e4f0Fn = void* NFS_THISCALL(void* self, unsigned first,
                                           unsigned second);

// 0x0062E4F0, 84 bytes. ENISOverlayMessage MakeEvent callback (slot 66 of
// the table at 0x008F6084): takes a 0x10-byte record from the queue at
// 0x00920390 and, when there is one, constructs it with 0x00623060 from
// the payload words at +0x4 and +0x8. Answers the constructor's `this`;
// on a null record the original leaves the advanced cursor in eax, and so
// does this. cdecl, one stack word, bare `ret`. The EH frame only unwinds.
void* Make_62e4f0(void* payload) {
    const unsigned address = Global<unsigned>(::nfs::message::EventArenaCursorAddress());
    const unsigned next = address + 0x10u;
    Global<unsigned>(::nfs::message::EventArenaCursorAddress()) = next;
    if (address == 0u) {
        return reinterpret_cast<void*>(next);
    }
    return ::nfs::CodeAt<Overlay62e4f0Fn>(0x00623060u)(
        reinterpret_cast<void*>(address), At<unsigned>(payload, 0x4),
        At<unsigned>(payload, 0x8));
}

}  // namespace nfs::init

NFS_BIND_CODE(0x0062e4f0, nfs::init::Make_62e4f0);
NFS_DIAGNOSTIC_CODE(0x0062e4f0, nfs::init::Make_62e4f0);
