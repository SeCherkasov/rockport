#include "game/race/parameters/race_parameters.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void* NFS_THISCALL RecordAt_56dbe0(void* self, int index);
}  // namespace nfs::frontend
namespace nfs::race {
}  // namespace nfs::race



// StoreEventHash, EA library unit 02.

namespace nfs::frontend {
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

// 0x007A30C0, 94 bytes. Records the event hash of a race (0x005FAB40,
// thiscall) on the player record at *0x0091CF90: with bits 3 and 6 of its
// +0x12C both clear the slot comes from the record's table by race type
// (0x005FAA20, thiscall; 0x0056DBE0, thiscall, `ret 0x4`), else it is the
// word at +0x18C. A null race does nothing. Stdcall, `ret 0x4`.
using Record7a30c0Fn = void* NFS_THISCALL(void* self, int index);

void NFS_THISCALL StoreEventHash_7a30c0(void* /*self*/, void* race) {
    if (race == nullptr) {
        return;
    }
    void* const record = NFS_OBJ(bss_0091CF90, .field_00);
    const unsigned flags = At<unsigned>(record, 0x12c);
    if (((flags >> 3) & 1u) == 0 && ((flags >> 6) & 1u) == 0) {
        const int type = static_cast<int>(reinterpret_cast<const ::nfs::race::RaceParameters*>(race)->RaceType());
        unsigned* const slot = static_cast<unsigned*>(
            ::nfs::Named<Record7a30c0Fn>(&::nfs::frontend::RecordAt_56dbe0)(
                NFS_OBJ(bss_0091CF90, .field_00), type));
        *slot = static_cast<unsigned>(reinterpret_cast<const ::nfs::race::RaceParameters*>(race)->EventHash());
        return;
    }
    unsigned* const slot = &At<unsigned>(record, 0x18c);
    *slot = static_cast<unsigned>(reinterpret_cast<const ::nfs::race::RaceParameters*>(race)->EventHash());
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a30c0, nfs::frontend::StoreEventHash_7a30c0);
NFS_DIAGNOSTIC_CODE(0x007a30c0, nfs::frontend::StoreEventHash_7a30c0);
