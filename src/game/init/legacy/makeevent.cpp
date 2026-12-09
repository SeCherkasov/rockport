#include "game/message/events/arena_storage.h"
#include "core/field.h"
#include "game/message/events/event_scratch.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

using nfs::message::EventScratch;

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::init {
}  // namespace nfs::init



// MakeEvent, zMain.obj.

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

// The arena cursor is advanced whatever it held and only then is the old
// value tested, as every MakeEvent callback of zMain does.
unsigned Reserve_6233d0(unsigned size) {
    const unsigned cursor = Global<unsigned>(::nfs::message::EventArenaCursorAddress());
    Global<unsigned>(::nfs::message::EventArenaCursorAddress()) = cursor + size;
    return cursor;
}

}  // namespace

// 0x006389F0, 93 bytes. EGTriggerInternal MakeEvent callback: a 0x20
// record built by 0x006388F0 (thiscall, `ret 0xc`) from the words at
// 0x0091F1B8 and 0x0091F1B4 and the message word +0x4, pushed in reverse.
// Cdecl, one stack word, bare `ret`. The EH frame only unwinds.
void MakeEvent_6389f0(void* message) {
    using MakeFn = void NFS_THISCALL(void* self, unsigned a, unsigned b,
                                     unsigned c);
    const unsigned address = Reserve_6233d0(0x20u);
    if (address == 0u) {
        return;
    }
    const unsigned word = At<unsigned>(message, 0x4);
    ::nfs::CodeAt<MakeFn>(0x006388f0u)(
        reinterpret_cast<void*>(address), EventScratch::Word(EventScratch::Slot::SourceKey),
        EventScratch::Word(EventScratch::Slot::TriggerPayload), word);
}

}  // namespace nfs::init

namespace nfs::init {
// 0x00639980, 98 bytes. ENISCarShake MakeEvent callback: a 0x20 record
// from the arena, built by 0x00639890 (thiscall, `ret 0x14`) from the
// message words +0x4..+0x10 and the handle at 0x0091F1B8, read first.
// Cdecl, one stack word (E+4, read at 0x006399BA as [esp+0x18] with 0x14
// pushed), bare `ret`. The EH frame only unwinds.
void MakeEvent_639980(void* message) {
    using MakeFn = void NFS_THISCALL(void* self, unsigned a, unsigned b,
                                     unsigned c, unsigned d, unsigned handle);
    const unsigned address = Reserve_6233d0(0x20u);
    if (address == 0u) {
        return;
    }
    const unsigned handle = EventScratch::Word(EventScratch::Slot::SourceKey);
    ::nfs::CodeAt<MakeFn>(0x00639890u)(
        reinterpret_cast<void*>(address), At<unsigned>(message, 0x4),
        At<unsigned>(message, 0x8), At<unsigned>(message, 0xc),
        At<unsigned>(message, 0x10), handle);
}

}  // namespace nfs::init

namespace nfs::init {
// 0x0063A030, 94 bytes. ENISNeutralRev MakeEvent callback: a 0x20 record
// built by 0x00639F20 (thiscall, `ret 0x10`) from the message words
// +0x4, +0x8, +0xC and the handle at 0x0091F1B8. Cdecl, one stack word,
// bare `ret`. The EH frame only unwinds.
void MakeEvent_63a030(void* message) {
    using MakeFn = void NFS_THISCALL(void* self, unsigned a, unsigned b,
                                     unsigned c, unsigned handle);
    const unsigned address = Reserve_6233d0(0x20u);
    if (address == 0u) {
        return;
    }
    const unsigned handle = EventScratch::Word(EventScratch::Slot::SourceKey);
    ::nfs::CodeAt<MakeFn>(0x00639f20u)(
        reinterpret_cast<void*>(address), At<unsigned>(message, 0x4),
        At<unsigned>(message, 0x8), At<unsigned>(message, 0xc), handle);
}

}  // namespace nfs::init

NFS_BIND_CODE(0x006389f0, nfs::init::MakeEvent_6389f0);
NFS_DIAGNOSTIC_CODE(0x006389f0, nfs::init::MakeEvent_6389f0);
NFS_BIND_CODE(0x00639980, nfs::init::MakeEvent_639980);
NFS_DIAGNOSTIC_CODE(0x00639980, nfs::init::MakeEvent_639980);
NFS_BIND_CODE(0x0063a030, nfs::init::MakeEvent_63a030);
NFS_DIAGNOSTIC_CODE(0x0063a030, nfs::init::MakeEvent_63a030);
