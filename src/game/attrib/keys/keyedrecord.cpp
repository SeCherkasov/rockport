#include "game/race/status/race_publication.h"
#include "game/message/events/original_event_tables.h"
#include "game/frontend/map/marker_record_bank.h"
#include "game/race/parameters/race_parameters.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/attrib/legacy/class_008a7a9c.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void NFS_THISCALL DispatchByKind_5a62d0(void* self, void* owner, unsigned char flag);
}  // namespace nfs::attrib
namespace nfs::frontend {
void FlagPartSlot_577680(void* record);
}  // namespace nfs::frontend



// 0x0062AA90, 275 bytes, thiscall, `ret 0x4` -- `this` in ecx (`mov edi,ecx`
// at 0x0062AAA9) and one stack word, the name of a collection. Three callers,
// 0x006119F0, 0x0062ABE0 and 0x0062C2D0. The answer is `this` (0x0062AB93),
// which is what a constructor does.
//
// The object takes the vtable 0x008A7A9C, the constant 0x10 at +0x04 and the
// name at +0x08, and a local handle is bound to the collection of class
// 0x5CEA9D46 under that name. Both of this body's fallbacks are the block of
// zeros written out as its own address (0x0062AAEF and 0x0062AB10) -- MSVC
// inlined DefaultValuePtr here rather than calling it, which is why attrib.h
// keeps kDefaultValue as a name.
//
// Two attributes are read off the handle: 0x0E0113FE and 0x06A077D5, both as
// whole words. The first decides everything.
//
//  * Not zero: 0x00577680 gets the handle and nothing else happens
//    (0x0062AB3D).
//  * Zero and the second word not zero: a flag is worked out and 0x005A62D0
//    is given the handle and the flag on the fixed object at 0x0091D928. The
//    flag is one unless the global at 0x0091E000 is there AND 0x005FBE00
//    answers true through its +0x1968 -- the `jne` at 0x0062AB66 is what makes
//    those two the same path.
//  * Zero and the second word zero: nothing.
//
// The flag lives in the incoming argument's own stack slot, which MSVC reused
// once the name had been copied to +0x08: the byte writes at 0x0062AB61 and
// 0x0062AB68 go over its low byte and 0x0062AB6D reads the slot back as a
// whole word. Only the low byte reaches the callee -- dispatchkind.cpp has it
// declared `unsigned char` -- so the three stale bytes above it decide
// nothing, and the flag is written out here as the byte it is.
//
// The MSVC exception frame -- `push -1`, the scope table at 0x00877840, the
// fs:0 link and the state writes at 0x0062AAC4, 0x0062AB02 and 0x0062AB85 --
// is not reproduced: its one job is to release the local handle on a throw
// this build cannot produce.

namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x00577680, ours since frontend/screenrecords.cpp: cdecl, one word.
using FlagPartSlotFn = void(void* record);

// 0x005FBE00, ours since attrib/readers.cpp: thiscall, no stack words.

// 0x005A62D0, ours since attrib/dispatchkind.cpp: thiscall, two words.
using DispatchFn = void NFS_THISCALL(void* self, void* owner,
                                     unsigned char flag);

inline constexpr unsigned kChainClassKey = 0x5cea9d46u;
inline constexpr unsigned kFirstKey = 0x0e0113feu;
inline constexpr unsigned kSecondKey = 0x06a077d5u;

}  // namespace

void* NFS_THISCALL ConstructKeyedRecord_62aa90(void* self,
                                               unsigned collection_key) {
    auto* const obj = static_cast<::nfs::attrib::Class_008A7A9C*>(self);
    obj->field_4 = 0x10u;
    obj->field_0 = NFS_AT(rdata_008A7A9C);
    obj->field_8 = collection_key;

    CollectionHandle handle;
    HandleInit(&handle, FindCollection(kChainClassKey, collection_key), 0u,
               nullptr);
    if (handle.base == 0u) {
        handle.base = reinterpret_cast<unsigned>(kDefaultValue);
    }

    void* first = handle.ValuePointer(kFirstKey, 0);
    if (first == nullptr) {
        first = kDefaultValue;
    }
    const unsigned marked = At<unsigned>(first, 0);

    void* second = handle.ValuePointer(kSecondKey, 0);
    if (second == nullptr) {
        second = kDefaultValue;
    }
    const unsigned wanted = At<unsigned>(second, 0);

    if (marked != 0u) {
        ::nfs::Named<FlagPartSlotFn>(&::nfs::frontend::FlagPartSlot_577680)(&handle);
    } else if (wanted != 0u) {
        unsigned char flag = 1;
        void* const owner = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
        if (owner != nullptr &&
            static_cast<unsigned char>(reinterpret_cast<const ::nfs::race::RaceParameters*>(At<void*>(owner, 0x1968))->ReadFlag(0xf2fe50d7u, 6u)) !=
                0) {
            flag = 0;
        }
        ::nfs::Named<DispatchFn>(&::nfs::attrib::DispatchByKind_5a62d0)(
            &::nfs::frontend::CareerMarkerRecords(), &handle, flag);
    }

    HandleRelease(&handle);
    return self;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0062aa90, nfs::attrib::ConstructKeyedRecord_62aa90);
NFS_DIAGNOSTIC_CODE(0x0062aa90, nfs::attrib::ConstructKeyedRecord_62aa90);
