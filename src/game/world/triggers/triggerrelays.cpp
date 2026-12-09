#include "core/hook.h"
#include "core/original.h"
#include "game/world/triggers/wtrigger.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
unsigned NFS_THISCALL Notify_728920(void* self);
}  // namespace nfs::world



// Scenery and trigger entry points that change a word and pass the object
// on.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x00667BF0, 24 bytes. Masks the 16-bit flags at +0x04 with `keep`, sets
// `set` and notifies the scenery (0x00728920, thiscall, no stack words),
// returning its answer. Dead in the retail build. thiscall, two stack
// words, `ret 8`.
using Notify667bf0Fn = unsigned NFS_THISCALL(void* self);

unsigned NFS_THISCALL SetFlags_667bf0(void* self, unsigned keep,
                                      unsigned set) {
    At<unsigned short>(self, 0x4) = static_cast<unsigned short>(
        (keep & At<unsigned short>(self, 0x4)) | set);
    return ::nfs::Named<Notify667bf0Fn>(&::nfs::world::Notify_728920)(self);
}

// 0x00667FA0, 10 bytes. Fires the events of the trigger held at +0x00 with
// 0 (WTrigger::FireEvents, 0x007668A0, thiscall, ret 4), returning its
// answer. Dead in the retail build. thiscall, no stack words, `ret`.
unsigned NFS_THISCALL FireHeld_667fa0(void* self) {
    return WTrigger::FireEvents(At<WTrigger*>(self, 0x0), 0);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00667bf0, nfs::world::SetFlags_667bf0);
NFS_DIAGNOSTIC_CODE(0x00667bf0, nfs::world::SetFlags_667bf0);
NFS_BIND_CODE(0x00667fa0, nfs::world::FireHeld_667fa0);
NFS_DIAGNOSTIC_CODE(0x00667fa0, nfs::world::FireHeld_667fa0);
