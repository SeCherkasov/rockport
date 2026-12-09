#include "game/message/events/original_event_tables.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/message/legacy/efadescreenoff.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::file {
void RaiseGlobal_64a7a0(int value);
}  // namespace nfs::file



// EFadeScreenOff, zMain.obj.

namespace nfs::init {

// 0x00621E80, 87 bytes. Constructor: +0x4 takes 0x10, +0x0 the vtable
// 0x008A6C34 and +0x8 the stack word; then 0x0064A7A0 (cdecl, one word)
// is called with 2. Answers the object. Thiscall, one stack word,
// `ret 0x4`. The EH frame only unwinds.
void* NFS_THISCALL Construct_621e80(void* self, unsigned value) {
    auto* const event = static_cast<::nfs::message::EFadeScreenOff*>(self);
    using RaiseFn = void(int level);
    event->field_4 = 0x10u;
    event->field_0 = NFS_AT(fadeScreenOffEventDispatch);
    event->field_8 = value;
    ::nfs::Named<RaiseFn>(&::nfs::file::RaiseGlobal_64a7a0)(2);
    return self;
}

}  // namespace nfs::init

NFS_BIND_CODE(0x00621e80, nfs::init::Construct_621e80);
NFS_DIAGNOSTIC_CODE(0x00621e80, nfs::init::Construct_621e80);
