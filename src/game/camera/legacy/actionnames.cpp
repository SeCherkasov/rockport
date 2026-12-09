#include "core/original.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "game/camera/controllers/camera_director_name_record.h"
#include "game/camera/original_data/objects.h"
#include "core/hook.h"

// The class-name record of the camera director's actions: 0x00473940 and six
// more.
//
// MSVC's magic static, spelled out. Each of the seven owns a sixteen-byte
// record in .data followed by a flag word, and the record is filled the first
// time the function is asked for it and never again: the sixty-four-bit hash
// of the name, then the thirty-two-bit one, then the name itself. The answer
// is the address of the record, and every caller reads it as a whole.
//
// The flag is read as a byte and set as a word -- the original does both, and
// the byte it reads is the low one of the word it writes. It is set before the
// hashing rather than after, so a name that hashed its way into a fault would
// leave the record half-built and the flag saying otherwise; that is the
// original's ordering and it is kept.
//
// The exception frame around it is not reproduced. Its whole job is unwinding
// a static whose constructor threw, and this module is built without
// unwinding; msvc/... does the same wherever a frame stands over nothing that
// can throw here.
//
// Both hashes are ours -- core/hash.cpp and hash/hash64.cpp -- so they go by
// name. Through their addresses the call would meet our own jump and come
// straight back.

namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs

namespace nfs::hash {
unsigned long long Hash64String(const char* text);
}  // namespace nfs::hash

namespace nfs::camera {

using HashStringFn = decltype(::nfs::HashString);

using Hash64Words = unsigned long long __attribute__((aligned(4), may_alias));

template <auto Record, auto Name>
const void* ActionNameRecord() {
    auto& record = *reinterpret_cast<DirectorActionNameRecord*>(Record.Address());
    if ((*reinterpret_cast<const unsigned char*>(&record.initialized) & 1u) == 0u) {
        record.initialized |= 1u;

        const char* const name = reinterpret_cast<const char*>(Name.Address());
        *reinterpret_cast<Hash64Words*>(&record.name.hashLow) =
            ::nfs::hash::Hash64String(name);
        record.name.hash = ::nfs::Named<HashStringFn>(&::nfs::HashString)(name);
        record.name.text = name;
    }
    return &record.name;
}

}  // namespace nfs::camera

// "CDActionShowcase"
NFS_BIND_CODE(0x00473940, nfs::camera::ActionNameRecord<NFS_COPY_LOCATION(bss_00911238), NFS_COPY_LOCATION(rdata_00894C70)>);
NFS_DIAGNOSTIC_CODE(0x00473940, nfs::camera::ActionNameRecord<NFS_COPY_LOCATION(bss_00911238), NFS_COPY_LOCATION(rdata_00894C70)>);
// "CDActionIce"
NFS_BIND_CODE(0x00473e00, nfs::camera::ActionNameRecord<NFS_COPY_LOCATION(bss_00911250), NFS_COPY_LOCATION(rdata_00894CBC)>);
NFS_DIAGNOSTIC_CODE(0x00473e00, nfs::camera::ActionNameRecord<NFS_COPY_LOCATION(bss_00911250), NFS_COPY_LOCATION(rdata_00894CBC)>);
// "CDActionDrive"
NFS_BIND_CODE(0x00481150, nfs::camera::ActionNameRecord<NFS_COPY_LOCATION(bss_00911288), NFS_COPY_LOCATION(rdata_00894C1C, 0x4)>);
NFS_DIAGNOSTIC_CODE(0x00481150, nfs::camera::ActionNameRecord<NFS_COPY_LOCATION(bss_00911288), NFS_COPY_LOCATION(rdata_00894C1C, 0x4)>);
// "CDActionTrackCar"
NFS_BIND_CODE(0x00481370, nfs::camera::ActionNameRecord<NFS_COPY_LOCATION(bss_009112A0), NFS_COPY_LOCATION(rdata_00894FE8)>);
NFS_DIAGNOSTIC_CODE(0x00481370, nfs::camera::ActionNameRecord<NFS_COPY_LOCATION(bss_009112A0), NFS_COPY_LOCATION(rdata_00894FE8)>);
// "CDActionTrackCop"
NFS_BIND_CODE(0x00481570, nfs::camera::ActionNameRecord<NFS_COPY_LOCATION(bss_009112B8), NFS_COPY_LOCATION(rdata_00894FFC)>);
NFS_DIAGNOSTIC_CODE(0x00481570, nfs::camera::ActionNameRecord<NFS_COPY_LOCATION(bss_009112B8), NFS_COPY_LOCATION(rdata_00894FFC)>);
// "CDActionDebug"
NFS_BIND_CODE(0x00481810, nfs::camera::ActionNameRecord<NFS_COPY_LOCATION(bss_009112D0), NFS_COPY_LOCATION(rdata_00895228)>);
NFS_DIAGNOSTIC_CODE(0x00481810, nfs::camera::ActionNameRecord<NFS_COPY_LOCATION(bss_009112D0), NFS_COPY_LOCATION(rdata_00895228)>);
// "CDActionDebugWatchCar"
NFS_BIND_CODE(0x00481ac0, nfs::camera::ActionNameRecord<NFS_COPY_LOCATION(bss_009112E8), NFS_COPY_LOCATION(rdata_00895264)>);
NFS_DIAGNOSTIC_CODE(0x00481ac0, nfs::camera::ActionNameRecord<NFS_COPY_LOCATION(bss_009112E8), NFS_COPY_LOCATION(rdata_00895264)>);
