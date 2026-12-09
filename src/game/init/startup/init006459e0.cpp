#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/input/bindings/pad_registrations.h"
#include "game/input/devices/device_runtime_slots.h"
#include "game/message/sequencer/event_sequencer.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
unsigned HashUpper(const char* text);
}  // namespace nfs::str



// Wave-3 draft bodies of zMain.obj (init), agent 3, part 1.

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

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x00460BC0 -- bStringHashUpper, cdecl, one word.
using Hash634da0Fn = unsigned(const char* text);

// 0x00634DA0, 78 bytes. The upper-case hash of a player's name: kind 1
// reads the record at [0x0091F1D8], kind 3 the one at [0x0091F150], and
// the name is at +0x114. Any other kind, a null record or a null +0x4
// hashes the empty text 0x00890978; a null +0x114 answers 0 (both tests
// kept, done on the address as the original does). Stdcall, `ret 0x4`.
unsigned NFS_THISCALL NameHash_634da0(void* /*self*/, int kind) {
    unsigned record = 0;
    if (kind == 1) {
        record = reinterpret_cast<unsigned>(input::KeyboardRegistrationStorage());
    } else if (kind == 3) {
        record = reinterpret_cast<unsigned>(::nfs::input::PadRegistrations::Global().slots[0]);
    }
    if (record != 0 && record + 0x4u != 0) {
        const unsigned name = record + 0x114u;
        if (name == 0) {
            return 0;
        }
        return ::nfs::Named<Hash634da0Fn>(&::nfs::str::HashUpper)(
            reinterpret_cast<const char*>(name));
    }
    return ::nfs::Named<Hash634da0Fn>(&::nfs::str::HashUpper)(
        reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)));
}




}  // namespace nfs::init

NFS_BIND_CODE(0x00634da0, nfs::init::NameHash_634da0);
NFS_DIAGNOSTIC_CODE(0x00634da0, nfs::init::NameHash_634da0);
