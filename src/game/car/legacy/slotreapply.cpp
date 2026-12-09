#include <bit>
#include "game/attrib/vehicle/junkman_slot_operations.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"
#include "game/attrib/vehicle/junkman_slot_table.h"

#include "game/attrib/instances/attrib.h"

namespace nfs::attrib {
bool ReadFlagBit_66b8b0(void* owner, unsigned bit);;
using ReadFlagBit_66b8b0Fn = bool(void* owner, unsigned bit);;
}  // namespace nfs::attrib

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
}  // namespace nfs::attrib



// Belongs next to car/refreshslots.cpp and car/physicshelpers4.cpp, which
// run this body for slots 0..6: one upgrade slot of a vehicle's physics
// taken off and put back at the level it had.

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x0066B8B0, cdecl, two words: whether the slot is fitted (al).
using Has67c220Fn = bool (void* object, unsigned slot);
// 0x00678AD0 Physics::Upgrades::SetLevel, cdecl, three words.
using SetLevel67c220Fn = unsigned char(void* object, unsigned slot,
                                       int level);

// 0x00677A80 -- take the slot off: the slot in eax (`mov ebx,eax`), the
// object in edi (`test BYTE PTR [edi+0x10],1`), nothing on the stack, bare
// `ret`; its answer is not read.
NFS_PASS_EAX_EDI_CDECL_R(0, void, Remove_67c220,
                         (unsigned /*slot*/, void* /*object*/), 0x00677a80u)

}  // namespace

// 0x0067C220, 109 bytes. cdecl, two words (the object and the slot), bare
// `ret`; none of the four callers reads eax.
//
// 0x0067C225..0x0067C238: only an object with bit 0 of +0x10.
// 0x0067C23A..0x0067C250: the slot table at 0x008F87A0, 0x1C bytes an entry,
//   ends at the first entry whose +8 is zero; no entry for the slot, nothing.
// 0x0067C251..0x0067C264: an entry whose +8 is zero, or a slot not fitted,
//   is left alone.
// 0x0067C266..0x0067C286: the level read, the slot taken off (0x00677A80),
//   and set again at that level when it was above zero.
void Reapply_67c220(void* object, unsigned slot) {
    if ((At<unsigned char>(object, 0x10u) & 1u) == 0) {
        return;
    }
    unsigned char* entry = ::nfs::OpaqueAt<unsigned char>(::nfs::attrib::JunkmanSlotTableAddress());
    if (At<int>(entry, 8u) == 0) {
        return;
    }
    while (At<unsigned>(entry, 0u) != slot) {
        const int next = At<int>(entry, 0x24u);
        entry += 0x1c;
        if (next == 0) {
            return;
        }
    }
    if (At<int>(entry, 8u) == 0) {
        return;
    }
    if (::nfs::Named<::nfs::attrib::ReadFlagBit_66b8b0Fn>(&::nfs::attrib::ReadFlagBit_66b8b0)(object, slot) == 0) {
        return;
    }
    const int level =
        std::bit_cast<int>(::nfs::attrib::JunkmanSlotOperations::ReadLevel(object, slot));
    Remove_67c220(slot, object);
    if (level > 0) {
        ::nfs::CodeAt<SetLevel67c220Fn>(0x00678ad0u)(object, slot, level);
    }
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0067c220, nfs::car::Reapply_67c220);
NFS_DIAGNOSTIC_CODE(0x0067c220, nfs::car::Reapply_67c220);
