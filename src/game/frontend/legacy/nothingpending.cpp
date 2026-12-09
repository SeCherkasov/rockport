#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/map/marker_record_bank.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// NothingPending, EA library unit 02.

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

// 0x007A3860, 51 bytes. Answers true when no racer slot is busy (the
// counter 0x005811A0, thiscall on [[0x0091CF90]+0x10]+0x414, below 1,
// signed jge at 0x007A3879) and the table at 0x0091D928 holds no match
// for (0x15, 0) (0x00576F10, thiscall, ret 0x8; jle at 0x007A388D).
// cdecl, ret.
using Match7a3860Fn = int NFS_THISCALL(void* self, unsigned first,
                                       unsigned second);

bool NothingPending_7a3860() {
    void* const racers =
        static_cast<unsigned char*>(
            At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10)) + 0x414;
    if (static_cast<FEPlayerCarDB*>(racers)->CountIdleCareerRows() >= 1) {
        return false;
    }
    return ::nfs::CodeAt<Match7a3860Fn>(0x00576f10u)(
               &::nfs::frontend::CareerMarkerRecords(), 0x15u, 0u) <= 0;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a3860, nfs::frontend::NothingPending_7a3860);
NFS_DIAGNOSTIC_CODE(0x007a3860, nfs::frontend::NothingPending_7a3860);
