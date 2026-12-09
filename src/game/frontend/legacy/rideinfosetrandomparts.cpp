#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/rideinfo.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend
namespace nfs::math {
}  // namespace nfs::math



// RideInfo_SetRandomParts, zWorld.obj.

namespace nfs::frontend {
namespace {
// 0x007594A0, RideInfo::ApplyDefaultParts.

// 0x0045DA30, cdecl. Answers which of three arrangements is wanted.
using ArrangementFn = unsigned (int which);

// 0x007596E0, thiscall, two stack arguments, callee cleanup of eight bytes.

}  // namespace

// ---------------------------------------------------------------------------
// 0x0075B220 -- ask for the slots one of three arrangements wants.
//
// thiscall, no stack arguments, bare `ret`. Two callers, 0x005E8E60 and
// 0x007B4580, and neither reads what is left in `eax`.
//
// The arrangement comes from 0x0045DA30 with a three. The original is a
// `switch` whose case two runs on into case one -- the seven slots of the
// long arrangement and then the six they share -- and whose default asks for
// nothing at all.
void NFS_THISCALL RideInfo_SetRandomParts(void* self) {
    auto* const ride = static_cast<RideInfo*>(self);
    RideInfo::ApplyDefaultParts(ride);

    const int arrangement = ::nfs::CodeAt<ArrangementFn>(0x0045da30u)(3);
    if (arrangement == 0) {
        RideInfo::SetRandomPart(ride, 0x17, -1);
        RideInfo::SetRandomPart(ride, 0x2c, -1);
        RideInfo::SetRandomPart(ride, 0x4c, -1);
        RideInfo::SetRandomPart(ride, 0x42, -1);
        RideInfo::SetRandomPart(ride, 0x4e, -1);
        return;
    }

    if (arrangement != 1 && arrangement != 2) {
        return;
    }

    if (arrangement == 2) {
        RideInfo::SetRandomPart(ride, 0x17, -1);
        RideInfo::SetRandomPart(ride, 0x2c, -1);
        RideInfo::SetRandomPart(ride, 0x42, -1);
        RideInfo::SetRandomPart(ride, 0x4e, -1);
        RideInfo::SetRandomPart(ride, 0x83, -1);
        RideInfo::SetRandomPart(ride, 0x3e, -1);
        RideInfo::SetRandomPart(ride, 0x3f, -1);
    }

    RideInfo::SetRandomPart(ride, 0x4c, -1);
    RideInfo::SetRandomPart(ride, 0x4d, -1);
    RideInfo::SetRandomPart(ride, 0x4f, -1);
    RideInfo::SetRandomPart(ride, 0x50, -1);
    RideInfo::SetRandomPart(ride, 0x51, -1);
    RideInfo::SetRandomPart(ride, 0x52, -1);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0075b220, nfs::frontend::RideInfo_SetRandomParts);
NFS_DIAGNOSTIC_CODE(0x0075b220, nfs::frontend::RideInfo_SetRandomParts);
