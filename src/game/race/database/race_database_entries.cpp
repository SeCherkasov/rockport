#include "game/race/database/race_database.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::race {
int NFS_THISCALL DeserializeBins_5e98d0(void* self, const unsigned char* block) {
    return static_cast<race::RaceDatabase*>(self)->LoadBinProgress(block);
}
}
namespace nfs::frontend {
void* NFS_THISCALL FindEntryByTag_5fb710(void* self, void* tag) {
    return static_cast<race::RaceDatabase*>(self)->FindByEventHash(reinterpret_cast<unsigned>(tag));
}
}
namespace nfs::race {
void NFS_THISCALL LoadBestScores_5fb770(void* self, const unsigned* records, unsigned count) {
    static_cast<race::RaceDatabase*>(self)->LoadScores(records, count);
}
}
namespace nfs::race {
const char* NFS_THISCALL GetNextDDayRace_600c30(void* self) {
    return static_cast<race::RaceDatabase*>(self)->NextDDayRace();
}
}
namespace nfs::race {
void NFS_THISCALL RefreshBins_6022a0(void* self) {
    static_cast<race::RaceDatabase*>(self)->RefreshBins();
}
}
namespace nfs::race {
void* NFS_THISCALL FindForActivity_6022d0(void* self, void* activity) {
    return static_cast<race::RaceDatabase*>(self)->FindForActivity(static_cast<const race::GameplayActivity*>(activity));
}
}
namespace nfs::race {
void* NFS_THISCALL AllocCustomRace_603440(void* self, void* source) {
    return race::RaceDatabase::CreateCustomRace(static_cast<race::RaceDatabase*>(self),
        static_cast<race::RaceParameters*>(source));
}
}
namespace nfs::sweep09 {
void* NFS_THISCALL FindByAttribValue_5e3980(void* self, unsigned number) {
    return static_cast<race::RaceDatabase*>(self)->FindBin(number);
}
}
namespace nfs::race {
void* NFS_THISCALL FindOrTake_5dca40(void* self, void* value) {
    return static_cast<race::RaceDatabase*>(self)->FindOrClaimScore(reinterpret_cast<unsigned>(value));
}
}
namespace nfs::attrib {
void* NFS_THISCALL FindByCollectionKey_600a20(const void* self, unsigned key) {
    return static_cast<const race::RaceDatabase*>(self)->FindByCollectionKey(key);
}
}
namespace nfs::attrib {
void NFS_THISCALL GRaceDatabase_ClearRaceScores(void* self) {
    static_cast<race::RaceDatabase*>(self)->ResetScores();
}
}
namespace nfs::attrib {
void* NFS_THISCALL ConstructRaceDatabase_6039c0(void* self) {
    return race::RaceDatabase::Construct(self);
}
}
namespace nfs::lua {
void NFS_THISCALL Init_603970(void* self) {
    static_cast<race::RaceDatabase*>(self)->InitializeRaces();
}
}
namespace nfs::race {
void NFS_THISCALL Allocate_6022f0(void* self) {
    static_cast<race::RaceDatabase*>(self)->AllocateScores();
}
}

NFS_BIND_CODE(0x005e98d0, nfs::race::DeserializeBins_5e98d0);
NFS_DIAGNOSTIC_CODE(0x005e98d0, nfs::race::DeserializeBins_5e98d0);
NFS_BIND_CODE(0x005fb710, nfs::frontend::FindEntryByTag_5fb710);
NFS_DIAGNOSTIC_CODE(0x005fb710, nfs::frontend::FindEntryByTag_5fb710);
NFS_BIND_CODE(0x005fb770, nfs::race::LoadBestScores_5fb770);
NFS_DIAGNOSTIC_CODE(0x005fb770, nfs::race::LoadBestScores_5fb770);
NFS_BIND_CODE(0x00600c30, nfs::race::GetNextDDayRace_600c30);
NFS_DIAGNOSTIC_CODE(0x00600c30, nfs::race::GetNextDDayRace_600c30);
NFS_BIND_CODE(0x006022a0, nfs::race::RefreshBins_6022a0);
NFS_DIAGNOSTIC_CODE(0x006022a0, nfs::race::RefreshBins_6022a0);
NFS_BIND_CODE(0x006022d0, nfs::race::FindForActivity_6022d0);
NFS_DIAGNOSTIC_CODE(0x006022d0, nfs::race::FindForActivity_6022d0);
NFS_BIND_CODE(0x00603440, nfs::race::AllocCustomRace_603440);
NFS_DIAGNOSTIC_CODE(0x00603440, nfs::race::AllocCustomRace_603440);
NFS_BIND_CODE(0x005e3980, nfs::sweep09::FindByAttribValue_5e3980);
NFS_DIAGNOSTIC_CODE(0x005e3980, nfs::sweep09::FindByAttribValue_5e3980);
NFS_BIND_CODE(0x005dca40, nfs::race::FindOrTake_5dca40);
NFS_DIAGNOSTIC_CODE(0x005dca40, nfs::race::FindOrTake_5dca40);
NFS_BIND_CODE(0x00600a20, nfs::attrib::FindByCollectionKey_600a20);
NFS_DIAGNOSTIC_CODE(0x00600a20, nfs::attrib::FindByCollectionKey_600a20);
NFS_BIND_CODE(0x00600b20, nfs::attrib::GRaceDatabase_ClearRaceScores);
NFS_DIAGNOSTIC_CODE(0x00600b20, nfs::attrib::GRaceDatabase_ClearRaceScores);
NFS_BIND_CODE(0x006039c0, nfs::attrib::ConstructRaceDatabase_6039c0);
NFS_DIAGNOSTIC_CODE(0x006039c0, nfs::attrib::ConstructRaceDatabase_6039c0);
NFS_BIND_CODE(0x00603970, nfs::lua::Init_603970);
NFS_DIAGNOSTIC_CODE(0x00603970, nfs::lua::Init_603970);
NFS_BIND_CODE(0x006022f0, nfs::race::Allocate_6022f0);
NFS_DIAGNOSTIC_CODE(0x006022f0, nfs::race::Allocate_6022f0);

namespace nfs::sweep09 {
void NFS_THISCALL RemoveFromFour_5dc970(void* self, void* race) {
    static_cast<race::RaceDatabase*>(self)->RemoveCustomRace(race);
}
}
NFS_BIND_CODE(0x005dc970, nfs::sweep09::RemoveFromFour_5dc970);
NFS_DIAGNOSTIC_CODE(0x005dc970, nfs::sweep09::RemoveFromFour_5dc970);

namespace nfs::sweep09 {
void NFS_THISCALL SetOrRemove_5e39e0(void* self, void* race) {
    race::RaceDatabase::RetireCustomRace(static_cast<race::RaceDatabase*>(self), race);
}
}
NFS_BIND_CODE(0x005e39e0, nfs::sweep09::SetOrRemove_5e39e0);
NFS_DIAGNOSTIC_CODE(0x005e39e0, nfs::sweep09::SetOrRemove_5e39e0);

namespace nfs::race {
void NFS_THISCALL Clear_5dc9d0(void* self) {
    static_cast<RaceDatabase*>(self)->ClearCurrentRace();
}
}
NFS_BIND_CODE(0x005dc9d0, nfs::race::Clear_5dc9d0);
NFS_DIAGNOSTIC_CODE(0x005dc9d0, nfs::race::Clear_5dc9d0);

namespace nfs::frontend {
void NFS_THISCALL SetSubject_600ab0(void* self, void* subject, int mode) {
    static_cast<race::RaceDatabase*>(self)->SelectCurrentRace(static_cast<race::RaceParameters*>(subject), mode);
}
}
NFS_BIND_CODE(0x00600ab0, nfs::frontend::SetSubject_600ab0);
NFS_DIAGNOSTIC_CODE(0x00600ab0, nfs::frontend::SetSubject_600ab0);

namespace nfs::sweep09 {
unsigned NFS_THISCALL SumFields04(void* self) {
    auto* const database = static_cast<race::RaceDatabase*>(self);
    return database->customRaceCount + database->raceCount;
}
}
NFS_BIND_CODE(0x005dc920, nfs::sweep09::SumFields04);
NFS_DIAGNOSTIC_CODE(0x005dc920, nfs::sweep09::SumFields04);

namespace nfs::race {
unsigned NFS_THISCALL RaceDatabase::ReadBinCount(const RaceDatabase* owner) {
    static_assert(offsetof(RaceDatabase, binCount) == 0x20);
    return owner->binCount;
}
}  // namespace nfs::race
NFS_BIND_CODE(0x005dc950, nfs::race::RaceDatabase::ReadBinCount);
NFS_DIAGNOSTIC_CODE(0x005dc950, nfs::race::RaceDatabase::ReadBinCount);

namespace nfs::race {
RaceParameters* NFS_THISCALL RaceDatabase::ReadStartupRace(const RaceDatabase* owner) {
    static_assert(offsetof(RaceDatabase, currentRace) == 0x2c);
    return owner->currentRace;
}
}  // namespace nfs::race
NFS_BIND_CODE(0x005dca00, nfs::race::RaceDatabase::ReadStartupRace);
NFS_DIAGNOSTIC_CODE(0x005dca00, nfs::race::RaceDatabase::ReadStartupRace);
