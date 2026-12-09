#pragma once

#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::copy {

struct PoliceDestroyedInPursuitName {
    char text[26];
    unsigned char unk_1A[2];
};
static_assert(sizeof(PoliceDestroyedInPursuitName) == 0x1c);
static_assert(offsetof(PoliceDestroyedInPursuitName, unk_1A) == 0x1a);

extern NFS_COPY_READONLY PoliceDestroyedInPursuitName policeDestroyedInPursuitName
    __asm__("policeDestroyedInPursuitName");

}  // namespace nfs::copy

namespace nfs::copy {
extern NFS_COPY_READONLY Rdata_00892B7C spikeStripsDodgedName __asm__("spikeStripsDodgedName");
}  // namespace nfs::copy

namespace nfs::copy {
extern NFS_COPY_READONLY Rdata_00892B98 roadblocksDodgedName __asm__("roadblocksDodgedName");
}  // namespace nfs::copy

namespace nfs::copy {
extern NFS_COPY_READONLY Rdata_00892EF0 policeDestroyedName __asm__("policeDestroyedName");
}  // namespace nfs::copy

namespace nfs::copy {
extern NFS_COPY_READONLY Rdata_00892FE8 pursuitDurationName __asm__("pursuitDurationName");
}  // namespace nfs::copy

namespace nfs::attrib::pursuit_stat_names {

inline const char* Duration() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<const char*>(0x00892FE8u);
#else
    return copy::pursuitDurationName.field_00;
#endif
}

inline const char* PoliceDestroyed() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<const char*>(0x00892EF0u);
#else
    return copy::policeDestroyedName.field_00;
#endif
}

inline const char* RoadblocksDodged() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<const char*>(0x00892B98u);
#else
    return copy::roadblocksDodgedName.field_00;
#endif
}

inline const char* SpikeStripsDodged() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<const char*>(0x00892B7Cu);
#else
    return copy::spikeStripsDodgedName.field_00;
#endif
}

inline const char* BountyInPursuit() {
    return reinterpret_cast<const char*>(NFS_AT(rdata_0089D5A0));
}

inline const char* Bounty() {
    return reinterpret_cast<const char*>(NFS_AT(rdata_0089D5B4));
}

inline const char* CostToStateInPursuit() {
    return reinterpret_cast<const char*>(NFS_AT(rdata_0089D5BC));
}

inline const char* CostToState() {
    return reinterpret_cast<const char*>(NFS_AT(rdata_0089D5D8));
}

inline const char* InfractionsInPursuit() {
    return reinterpret_cast<const char*>(NFS_AT(rdata_0089D5E8));
}

inline const char* Infractions() {
    return reinterpret_cast<const char*>(NFS_AT(rdata_0089D608));
}

inline const char* HelicoptersInPursuit() {
    return reinterpret_cast<const char*>(NFS_AT(rdata_0089D61C));
}

inline const char* Helicopters() {
    return reinterpret_cast<const char*>(NFS_AT(rdata_0089D638));
}

inline const char* RoadblocksDodgedInPursuit() {
    return reinterpret_cast<const char*>(NFS_AT(rdata_0089D648));
}

inline const char* SpikeStripsDodgedInPursuit() {
    return reinterpret_cast<const char*>(NFS_AT(rdata_0089D668));
}

inline const char* PoliceDestroyedInPursuit() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<const char*>(0x00891120u);
#else
    return copy::policeDestroyedInPursuitName.text;
#endif
}

inline const char* PoliceDamagedInPursuit() {
    return reinterpret_cast<const char*>(NFS_AT(rdata_0089D688));
}

inline const char* PoliceInPursuit() {
    return reinterpret_cast<const char*>(NFS_AT(rdata_0089D6A0));
}

inline const char* PoliceInvolved() {
    return reinterpret_cast<const char*>(NFS_AT(rdata_0089D6BC));
}

inline const char* DurationInPursuit() {
    return reinterpret_cast<const char*>(NFS_AT(rdata_0089D6CC));
}

inline const char* IconMarker() {
    return reinterpret_cast<const char*>(NFS_AT(rdata_008A3A8C));
}

}  // namespace nfs::attrib::pursuit_stat_names
