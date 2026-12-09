#include "game/race/database/race_bin.h"
#include "game/race/database/race_database.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::attrib {
void* NFS_THISCALL Construct_5e9be0(void* self, void* collection) {
    return static_cast<race::RaceBin*>(self)->Initialize(reinterpret_cast<unsigned>(collection));
}
void NFS_THISCALL GRaceBin_RefreshProgress(void* self) {
    static_cast<race::RaceBin*>(self)->RefreshProgress();
}
unsigned NFS_THISCALL CountMatchedCollections_5eb640(void* self, void* into) {
    return static_cast<race::RaceDatabase*>(self)->CollectBins(static_cast<race::RaceBin*>(into));
}
}  // namespace nfs::attrib

namespace nfs::race {
unsigned NFS_THISCALL Collect_5ed8f0(void* self) {
    return static_cast<RaceDatabase*>(self)->InitializeBins();
}
unsigned NFS_THISCALL EventHash_601020(void* instance, unsigned index) {
    return static_cast<RaceBin*>(instance)->EventHash(0xd5a174aau, index);
}
unsigned NFS_THISCALL EventHash_601060(void* instance, unsigned index) {
    return static_cast<RaceBin*>(instance)->EventHash(0xa7ef40efu, index);
}
unsigned NFS_THISCALL EventHash_6010a0(void* instance, unsigned index) {
    return static_cast<RaceBin*>(instance)->EventHash(0xb671abb6u, index);
}
const char* NFS_THISCALL Name_5dcfe0(void* self, unsigned index) {
    return static_cast<RaceBin*>(self)->Name(index);
}
unsigned NFS_THISCALL GetCompletedChallenges(const RaceBin* bin) {
    return bin->matched;
}
unsigned NFS_THISCALL GetAwardedRaceWins(const RaceBin* bin) {
    return bin->enabled;
}
unsigned NFS_THISCALL Get_5dd1e0(void* self, unsigned* out) {
    return static_cast<RaceBin*>(self)->StoreProgress(out);
}
unsigned NFS_THISCALL Set_5dd200(void* self, const unsigned* in) {
    return static_cast<RaceBin*>(self)->LoadProgress(in);
}
}  // namespace nfs::race

NFS_BIND_CODE(0x005e9be0, nfs::attrib::Construct_5e9be0);
NFS_DIAGNOSTIC_CODE(0x005e9be0, nfs::attrib::Construct_5e9be0);
NFS_BIND_CODE(0x006010e0, nfs::attrib::GRaceBin_RefreshProgress);
NFS_DIAGNOSTIC_CODE(0x006010e0, nfs::attrib::GRaceBin_RefreshProgress);
NFS_BIND_CODE(0x005eb640, nfs::attrib::CountMatchedCollections_5eb640);
NFS_DIAGNOSTIC_CODE(0x005eb640, nfs::attrib::CountMatchedCollections_5eb640);
NFS_BIND_CODE(0x005ed8f0, nfs::race::Collect_5ed8f0);
NFS_DIAGNOSTIC_CODE(0x005ed8f0, nfs::race::Collect_5ed8f0);
NFS_BIND_CODE(0x00601020, nfs::race::EventHash_601020);
NFS_DIAGNOSTIC_CODE(0x00601020, nfs::race::EventHash_601020);
NFS_BIND_CODE(0x00601060, nfs::race::EventHash_601060);
NFS_DIAGNOSTIC_CODE(0x00601060, nfs::race::EventHash_601060);
NFS_BIND_CODE(0x006010a0, nfs::race::EventHash_6010a0);
NFS_DIAGNOSTIC_CODE(0x006010a0, nfs::race::EventHash_6010a0);
NFS_BIND_CODE(0x005dcfe0, nfs::race::Name_5dcfe0);
NFS_DIAGNOSTIC_CODE(0x005dcfe0, nfs::race::Name_5dcfe0);
NFS_BIND_CODE(0x005dd1e0, nfs::race::Get_5dd1e0);
NFS_DIAGNOSTIC_CODE(0x005dd1e0, nfs::race::Get_5dd1e0);
NFS_BIND_CODE(0x005dd200, nfs::race::Set_5dd200);
NFS_DIAGNOSTIC_CODE(0x005dd200, nfs::race::Set_5dd200);

NFS_BIND_CODE(0x005dd1c0, nfs::race::GetCompletedChallenges);
NFS_DIAGNOSTIC_CODE(0x005dd1c0, nfs::race::GetCompletedChallenges);

NFS_BIND_CODE(0x005dd1d0, nfs::race::GetAwardedRaceWins);
NFS_DIAGNOSTIC_CODE(0x005dd1d0, nfs::race::GetAwardedRaceWins);
