#include "game/anim/controllers/camera_moment_records.h"
#if defined(__i386__)
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "platform/win32/collidewatch.h"
#include "game/anim/controllers/camera_moment_records.h"
#include "core/original_data/shared/objects.h"
#endif

namespace nfs::anim {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
const CameraMomentRecord cameraMomentRecords[kCameraMomentRecordCount] = {
    {"CameraCutMoment"},
    {"GasStationMoment"},
    {"FirehallMoment"},
    {"PoliceStationMoment"},
    {"WaterTowerMoment"},
    {"PorchCollapseMoment"},
    {"SignageCollapseMoment"},
    {"ScaffoldingCollapseMoment"},
    {"GazeboCollapseMoment"},
    {"FishMarketMoment"},
    {"BoatKnockdownMoment"},
    {"CopHitsObstructionMoment"},
    {"BustedMomentMarker"},
    {"TollboothMarker"},
    {"GarageMarker"},
    {"PoliceStationGroundMoment"},
    {"DriveInMoment"},
    {"TrailerParkMoment"},
    {"TorusRoofMoment"},
    {"AmphitheatreMoment"},
    {"StripMallMoment"},
};
#endif

#if defined(__i386__)
// 0x00445630. Twenty-one records of 0x1C bytes at 0x008930B0; the first of
// them begins with the string "CameraCutMoment". Out of range -- and the check
// is signed on both ends -- answers with the record at 0x00890978.
void* RecordAt_445630(int index) {
    if (const auto* const record = FindCameraMomentRecord(index))
        return const_cast<CameraMomentRecord*>(record);
    return reinterpret_cast<void*>(NFS_AT(sharedZeroSentinel));
}

#endif
}  // namespace nfs::anim

#if defined(__i386__)
NFS_BIND_CODE(0x00445630, nfs::anim::RecordAt_445630);
NFS_DIAGNOSTIC_CODE(0x00445630, nfs::anim::RecordAt_445630);

#endif
