#include "game/race/parameters/race_parameters.h"
#include "core/hook.h"

namespace nfs::attrib {
float NFS_THISCALL ReadFloat_5fc260(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->Read<float>(0x7585f041u);
}
}
namespace nfs::attrib {
float NFS_THISCALL GRaceParameters_GetMaxHeatLevel(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->Read<float>(0xf5a03629u);
}
}
namespace nfs::attrib {
float NFS_THISCALL GRaceParameters_GetMaxRaceHeatLevel(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->Read<float>(0xf5a03629u);
}
}
namespace nfs::attrib {
float NFS_THISCALL GRaceParameters_GetInitialPlayerSpeed(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->Read<float>(0x3a0e4b19u);
}
}
namespace nfs::attrib {
float NFS_THISCALL ReadFloat_5fc620(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->Read<float>(0xfb42c0b9u);
}
}
namespace nfs::attrib {
float NFS_THISCALL ReadFloat_5fc740(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->Read<float>(0x777ece27u);
}
}
namespace nfs::attrib {
float NFS_THISCALL GRaceParameters_GetCatchUpIntegral(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->Read<float>(0x4545ab74u);
}
}
namespace nfs::attrib {
float NFS_THISCALL GRaceParameters_GetCatchUpDerivative(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->Read<float>(0x515aa4e4u);
}
}
namespace nfs::attrib {
float NFS_THISCALL ReadFloat_5fccc0(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->Read<float>(0x9dff3c3du);
}
}
namespace nfs::attrib {
float NFS_THISCALL GRaceParameters_GetStartTime(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->Read<float>(0x839602abu);
}
}
namespace nfs::attrib {
float NFS_THISCALL ReadFloat_5fcd80(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->Read<float>(0xe0d01505u);
}
}
namespace nfs::attrib {
unsigned NFS_THISCALL ReadWord_5fabb0(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->Read<unsigned>(0xc64bc341u);
}
}
namespace nfs::attrib {
unsigned NFS_THISCALL ReadWord_5fc5c0(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->Read<unsigned>(0xc0eeb909u);
}
}
namespace nfs::attrib {
unsigned NFS_THISCALL ReadWord_5fc680(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->Read<unsigned>(0x462f2e36u);
}
}
namespace nfs::attrib {
unsigned NFS_THISCALL GRaceParameters_GetCatchUpSkill(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->Read<unsigned>(0x8069b5a9u);
}
}
namespace nfs::attrib {
unsigned NFS_THISCALL GRaceParameters_GetCatchUpSpread(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->Read<unsigned>(0xa18a07bau);
}
}
namespace nfs::attrib {
unsigned NFS_THISCALL ReadWord_5fcba0(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->Read<unsigned>(0x6319b692u);
}
}
namespace nfs::attrib {
unsigned NFS_THISCALL GRaceParameters_GetPhotoFinishCamera(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->Read<unsigned>(0x62dfc259u);
}
}
namespace nfs::attrib {
unsigned NFS_THISCALL GRaceParameters_GetPhotoFinishTexture(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->Read<unsigned>(0x38a3b53u);
}
}
namespace nfs::attrib {
unsigned NFS_THISCALL ReadWord_5fcde0(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->Read<unsigned>(0xcbd7adf9u);
}
}
namespace nfs::attrib {
unsigned char NFS_THISCALL GRaceParameters_GetNoPostRaceScreen(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->Read<unsigned char>(0x40f9929fu);
}
}
namespace nfs::attrib {
unsigned char NFS_THISCALL GRaceParameters_GetUseWorldHeatInRace(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->Read<unsigned char>(0x45f2ad6cu);
}
}
namespace nfs::attrib {
unsigned char NFS_THISCALL GRaceParameters_GetIsRollingStart(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->Read<unsigned char>(0xb809d19cu);
}
}
namespace nfs::attrib {
unsigned char NFS_THISCALL GRaceParameters_GetIsEpicPursuitRace(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->Read<unsigned char>(0x4393f69bu);
}
}
namespace nfs::attrib {
unsigned char NFS_THISCALL GRaceParameters_GetCatchUp(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->Read<unsigned char>(0x10db04e6u);
}
}
namespace nfs::attrib {
unsigned char NFS_THISCALL GRaceParameters_GetCatchUpOverride(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->Read<unsigned char>(0x9eb17c1eu);
}
}
namespace nfs::attrib {
unsigned char NFS_THISCALL ReadByte_5fc9e0(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->Read<unsigned char>(0xede6017eu);
}
}
namespace nfs::attrib {
unsigned char NFS_THISCALL GRaceParameters_GetCheckpointsVisible(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->Read<unsigned char>(0x2ad67092u);
}
}
namespace nfs::attrib {
unsigned char NFS_THISCALL ReadFlag_5fbcb0(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->ReadFlag(0xea855eafu, 2u);
}
}
namespace nfs::attrib {
unsigned char NFS_THISCALL ReadFlag_5fbd20(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->ReadFlag(0x8cb01abfu, 4u);
}
}
namespace nfs::attrib {
unsigned char NFS_THISCALL ReadFlag_5fbd90(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->ReadFlag(0xff5ee5d6u, 5u);
}
}
namespace nfs::attrib {
unsigned char NFS_THISCALL ReadFlag_5fbe00(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->ReadFlag(0xf2fe50d7u, 6u);
}
}
namespace nfs::attrib {
unsigned char NFS_THISCALL ReadFlag_5fbe70(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->ReadFlag(0x2b1f54f6u, 7u);
}
}
namespace nfs::attrib {
unsigned char NFS_THISCALL ReadFlag_5fbee0(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->ReadFlag(0x6a9a6f5bu, 8u);
}
}
namespace nfs::attrib {
unsigned char NFS_THISCALL GRaceParameters_GetRankPlayersByPoints(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->ReadFlag(0x5ec1880fu, 9u);
}
}
namespace nfs::attrib {
unsigned char NFS_THISCALL ReadFlag_5fbfc0(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->ReadFlag(0x9e7a18ceu, 10u);
}
}
namespace nfs::attrib {
unsigned char NFS_THISCALL GRaceParameters_GetCopsEnabled(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->ReadFlag(0x3918e889u, 11u);
}
}
namespace nfs::attrib {
unsigned char NFS_THISCALL ReadFlag_5fc0a0(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->ReadFlag(0xe47fe63u, 12u);
}
}
namespace nfs::attrib {
unsigned char NFS_THISCALL ReadFlag_5fc110(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->ReadFlag(0xa4e6fcfdu, 14u);
}
}
namespace nfs::attrib {
unsigned char NFS_THISCALL ReadFlag_5fc180(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->ReadFlag(0x1c650104u, 15u);
}
}
namespace nfs::attrib {
int NFS_THISCALL GRaceParameters_GetNumOpponents(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->Count<0x5839fa1au>();
}
}
namespace nfs::attrib {
unsigned NFS_THISCALL ReadCount_5fca40(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->RoutePointCount();
}
}
namespace nfs::attrib {
unsigned NFS_THISCALL GRaceParameters_GetNumShortcuts(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->Count<0x7b6d296eu>();
}
}
namespace nfs::attrib {
unsigned NFS_THISCALL ReadCount_5fcb20(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->Count<0xf380286bu>();
}
}
namespace nfs::attrib {
unsigned NFS_THISCALL GRaceParameters_GetBarrierCount(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->BarrierCount();
}
}
namespace nfs::attrib {
void* NFS_THISCALL GRaceParameters_GetShortcut(const void* self, int index) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->Shortcut(index);
}
}
namespace nfs::attrib {
void* NFS_THISCALL ReadLinked_5fb3b0(const void* self, int index) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->LinkedRoute(index);
}
}
namespace nfs::attrib {
const char* NFS_THISCALL ReadString_5fb420(const void* self, int index) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->BarrierName(index);
}
}
namespace nfs::attrib {
unsigned NFS_THISCALL ReadKey_5fb800(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->CollectionKey();
}
}
namespace nfs::attrib {
unsigned char NFS_THISCALL ReadFlag_5fbbd0(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->ReadFlag(0xb39ed8c3u, 0u);
}
}
namespace nfs::attrib {
unsigned char NFS_THISCALL ReadFlag_5fbc40(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->ReadFlag(0x39509746u, 1u);
}
}
namespace nfs::attrib {
unsigned char NFS_THISCALL GRaceParameters_GetIsCollectorsEditionRace(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->IsCollectorsEdition();
}
}
namespace nfs::attrib {
long double NFS_THISCALL GRaceParameters_GetForceHeatLevel(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->ForceHeatLevel();
}
}
namespace nfs::attrib {
void* NFS_THISCALL GRaceParameters_GetActivity(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->Activity();
}
}
namespace nfs::attrib {
void* NFS_THISCALL GRaceParameters_GetOpponentChar(const void* self, int index) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->OpponentCharacter(index);
}
}
namespace nfs::attrib {
int NFS_THISCALL RegionIndex_5faab0(void* self) {
    return static_cast<::nfs::race::RaceParameters*>(self)->RegionIndex();
}
}
namespace nfs::attrib {
bool NFS_THISCALL ReadRecordBit_5fac80(void* self) {
    return static_cast<::nfs::race::RaceParameters*>(self)->RecordBit();
}
}
namespace nfs::attrib {
bool NFS_THISCALL ReadFlag_5faf10(void* self) {
    return static_cast<::nfs::race::RaceParameters*>(self)->Read<unsigned>(0xb0a24adcu) != 0;
}
}
namespace nfs::attrib {
long double NFS_THISCALL GRaceParameters_GetCashValue(void* self) {
    return static_cast<::nfs::race::RaceParameters*>(self)->CashValue();
}
}
namespace nfs::attrib {
int NFS_THISCALL ReadWord_5fb990(void* self) {
    return static_cast<::nfs::race::RaceParameters*>(self)->RecordInteger();
}
}
namespace nfs::attrib {
long double NFS_THISCALL ReadScalar_5fbb60(void* self) {
    return static_cast<::nfs::race::RaceParameters*>(self)->RecordScalar();
}
}
namespace nfs::attrib {
unsigned NFS_THISCALL ReadNameHash_5fa9a0(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->NameHash();
}
}
namespace nfs::attrib {
int NFS_THISCALL ReadBandIndex_5fac10(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->BandIndex();
}
}
namespace nfs::attrib {
unsigned char NFS_THISCALL ReadStarPrefix_5fb4e0(const void* self, int index) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->BarrierHasPrefix(index);
}
}
namespace nfs::attrib {
int NFS_THISCALL ReadWord_5fb8b0(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->PackedInteger();
}
}
namespace nfs::attrib {
long double NFS_THISCALL ReadRatio_5fbad0(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->NormalizedScalar();
}
}
namespace nfs::attrib {
int NFS_THISCALL ReadBandIndexOrFlag_5fd240(const void* self) {
    return static_cast<const ::nfs::race::RaceParameters*>(self)->BandIndexOrCops();
}
}
namespace nfs::race {
unsigned NFS_THISCALL GetEventHash_5fab40(void* self) {
    return static_cast<::nfs::race::RaceParameters*>(self)->EventHash();
}
}
namespace nfs::race {
float NFS_THISCALL GetRaceLengthMeters_5fb850(void* self) {
    return static_cast<::nfs::race::RaceParameters*>(self)->RaceLengthMeters();
}
}
namespace nfs::race {
int NFS_THISCALL GetNumLaps_5fba00(void* self) {
    return static_cast<::nfs::race::RaceParameters*>(self)->LapCount();
}
}
namespace nfs::race {
const char* NFS_THISCALL GetEventID_5fba70(void* self) {
    return static_cast<::nfs::race::RaceParameters*>(self)->EventID();
}
}
namespace nfs::race {
unsigned char NFS_THISCALL IsAvailable_5fd160(void* self, int kind) {
    return ::nfs::race::RaceParameters::IsAvailable(self, kind);
}
}

NFS_BIND_CODE(0x005fabb0, nfs::attrib::ReadWord_5fabb0);
NFS_DIAGNOSTIC_CODE(0x005fabb0, nfs::attrib::ReadWord_5fabb0);
NFS_BIND_CODE(0x005facd0, nfs::attrib::GRaceParameters_GetNumOpponents);
NFS_DIAGNOSTIC_CODE(0x005facd0, nfs::attrib::GRaceParameters_GetNumOpponents);
NFS_BIND_CODE(0x005fbcb0, nfs::attrib::ReadFlag_5fbcb0);
NFS_DIAGNOSTIC_CODE(0x005fbcb0, nfs::attrib::ReadFlag_5fbcb0);
NFS_BIND_CODE(0x005fbd20, nfs::attrib::ReadFlag_5fbd20);
NFS_DIAGNOSTIC_CODE(0x005fbd20, nfs::attrib::ReadFlag_5fbd20);
NFS_BIND_CODE(0x005fbd90, nfs::attrib::ReadFlag_5fbd90);
NFS_DIAGNOSTIC_CODE(0x005fbd90, nfs::attrib::ReadFlag_5fbd90);
NFS_BIND_CODE(0x005fbe00, nfs::attrib::ReadFlag_5fbe00);
NFS_DIAGNOSTIC_CODE(0x005fbe00, nfs::attrib::ReadFlag_5fbe00);
NFS_BIND_CODE(0x005fbe70, nfs::attrib::ReadFlag_5fbe70);
NFS_DIAGNOSTIC_CODE(0x005fbe70, nfs::attrib::ReadFlag_5fbe70);
NFS_BIND_CODE(0x005fbee0, nfs::attrib::ReadFlag_5fbee0);
NFS_DIAGNOSTIC_CODE(0x005fbee0, nfs::attrib::ReadFlag_5fbee0);
NFS_BIND_CODE(0x005fbf50, nfs::attrib::GRaceParameters_GetRankPlayersByPoints);
NFS_DIAGNOSTIC_CODE(0x005fbf50, nfs::attrib::GRaceParameters_GetRankPlayersByPoints);
NFS_BIND_CODE(0x005fbfc0, nfs::attrib::ReadFlag_5fbfc0);
NFS_DIAGNOSTIC_CODE(0x005fbfc0, nfs::attrib::ReadFlag_5fbfc0);
NFS_BIND_CODE(0x005fc030, nfs::attrib::GRaceParameters_GetCopsEnabled);
NFS_DIAGNOSTIC_CODE(0x005fc030, nfs::attrib::GRaceParameters_GetCopsEnabled);
NFS_BIND_CODE(0x005fc0a0, nfs::attrib::ReadFlag_5fc0a0);
NFS_DIAGNOSTIC_CODE(0x005fc0a0, nfs::attrib::ReadFlag_5fc0a0);
NFS_BIND_CODE(0x005fc110, nfs::attrib::ReadFlag_5fc110);
NFS_DIAGNOSTIC_CODE(0x005fc110, nfs::attrib::ReadFlag_5fc110);
NFS_BIND_CODE(0x005fc180, nfs::attrib::ReadFlag_5fc180);
NFS_DIAGNOSTIC_CODE(0x005fc180, nfs::attrib::ReadFlag_5fc180);
NFS_BIND_CODE(0x005fc260, nfs::attrib::ReadFloat_5fc260);
NFS_DIAGNOSTIC_CODE(0x005fc260, nfs::attrib::ReadFloat_5fc260);
NFS_BIND_CODE(0x005fc2c0, nfs::attrib::GRaceParameters_GetMaxHeatLevel);
NFS_DIAGNOSTIC_CODE(0x005fc2c0, nfs::attrib::GRaceParameters_GetMaxHeatLevel);
NFS_BIND_CODE(0x005fc320, nfs::attrib::GRaceParameters_GetNoPostRaceScreen);
NFS_DIAGNOSTIC_CODE(0x005fc320, nfs::attrib::GRaceParameters_GetNoPostRaceScreen);
NFS_BIND_CODE(0x005fc380, nfs::attrib::GRaceParameters_GetUseWorldHeatInRace);
NFS_DIAGNOSTIC_CODE(0x005fc380, nfs::attrib::GRaceParameters_GetUseWorldHeatInRace);
NFS_BIND_CODE(0x005fc440, nfs::attrib::GRaceParameters_GetMaxRaceHeatLevel);
NFS_DIAGNOSTIC_CODE(0x005fc440, nfs::attrib::GRaceParameters_GetMaxRaceHeatLevel);
NFS_BIND_CODE(0x005fc4a0, nfs::attrib::GRaceParameters_GetInitialPlayerSpeed);
NFS_DIAGNOSTIC_CODE(0x005fc4a0, nfs::attrib::GRaceParameters_GetInitialPlayerSpeed);
NFS_BIND_CODE(0x005fc500, nfs::attrib::GRaceParameters_GetIsRollingStart);
NFS_DIAGNOSTIC_CODE(0x005fc500, nfs::attrib::GRaceParameters_GetIsRollingStart);
NFS_BIND_CODE(0x005fc560, nfs::attrib::GRaceParameters_GetIsEpicPursuitRace);
NFS_DIAGNOSTIC_CODE(0x005fc560, nfs::attrib::GRaceParameters_GetIsEpicPursuitRace);
NFS_BIND_CODE(0x005fc5c0, nfs::attrib::ReadWord_5fc5c0);
NFS_DIAGNOSTIC_CODE(0x005fc5c0, nfs::attrib::ReadWord_5fc5c0);
NFS_BIND_CODE(0x005fc620, nfs::attrib::ReadFloat_5fc620);
NFS_DIAGNOSTIC_CODE(0x005fc620, nfs::attrib::ReadFloat_5fc620);
NFS_BIND_CODE(0x005fc680, nfs::attrib::ReadWord_5fc680);
NFS_DIAGNOSTIC_CODE(0x005fc680, nfs::attrib::ReadWord_5fc680);
NFS_BIND_CODE(0x005fc740, nfs::attrib::ReadFloat_5fc740);
NFS_DIAGNOSTIC_CODE(0x005fc740, nfs::attrib::ReadFloat_5fc740);
NFS_BIND_CODE(0x005fc7a0, nfs::attrib::GRaceParameters_GetCatchUp);
NFS_DIAGNOSTIC_CODE(0x005fc7a0, nfs::attrib::GRaceParameters_GetCatchUp);
NFS_BIND_CODE(0x005fc800, nfs::attrib::GRaceParameters_GetCatchUpOverride);
NFS_DIAGNOSTIC_CODE(0x005fc800, nfs::attrib::GRaceParameters_GetCatchUpOverride);
NFS_BIND_CODE(0x005fc860, nfs::attrib::GRaceParameters_GetCatchUpSkill);
NFS_DIAGNOSTIC_CODE(0x005fc860, nfs::attrib::GRaceParameters_GetCatchUpSkill);
NFS_BIND_CODE(0x005fc8c0, nfs::attrib::GRaceParameters_GetCatchUpSpread);
NFS_DIAGNOSTIC_CODE(0x005fc8c0, nfs::attrib::GRaceParameters_GetCatchUpSpread);
NFS_BIND_CODE(0x005fc920, nfs::attrib::GRaceParameters_GetCatchUpIntegral);
NFS_DIAGNOSTIC_CODE(0x005fc920, nfs::attrib::GRaceParameters_GetCatchUpIntegral);
NFS_BIND_CODE(0x005fc980, nfs::attrib::GRaceParameters_GetCatchUpDerivative);
NFS_DIAGNOSTIC_CODE(0x005fc980, nfs::attrib::GRaceParameters_GetCatchUpDerivative);
NFS_BIND_CODE(0x005fc9e0, nfs::attrib::ReadByte_5fc9e0);
NFS_DIAGNOSTIC_CODE(0x005fc9e0, nfs::attrib::ReadByte_5fc9e0);
NFS_BIND_CODE(0x005fca40, nfs::attrib::ReadCount_5fca40);
NFS_DIAGNOSTIC_CODE(0x005fca40, nfs::attrib::ReadCount_5fca40);
NFS_BIND_CODE(0x005fca80, nfs::attrib::GRaceParameters_GetCheckpointsVisible);
NFS_DIAGNOSTIC_CODE(0x005fca80, nfs::attrib::GRaceParameters_GetCheckpointsVisible);
NFS_BIND_CODE(0x005fcae0, nfs::attrib::GRaceParameters_GetNumShortcuts);
NFS_DIAGNOSTIC_CODE(0x005fcae0, nfs::attrib::GRaceParameters_GetNumShortcuts);
NFS_BIND_CODE(0x005fcb20, nfs::attrib::ReadCount_5fcb20);
NFS_DIAGNOSTIC_CODE(0x005fcb20, nfs::attrib::ReadCount_5fcb20);
NFS_BIND_CODE(0x005fcb60, nfs::attrib::GRaceParameters_GetBarrierCount);
NFS_DIAGNOSTIC_CODE(0x005fcb60, nfs::attrib::GRaceParameters_GetBarrierCount);
NFS_BIND_CODE(0x005fcba0, nfs::attrib::ReadWord_5fcba0);
NFS_DIAGNOSTIC_CODE(0x005fcba0, nfs::attrib::ReadWord_5fcba0);
NFS_BIND_CODE(0x005fcc00, nfs::attrib::GRaceParameters_GetPhotoFinishCamera);
NFS_DIAGNOSTIC_CODE(0x005fcc00, nfs::attrib::GRaceParameters_GetPhotoFinishCamera);
NFS_BIND_CODE(0x005fcc60, nfs::attrib::GRaceParameters_GetPhotoFinishTexture);
NFS_DIAGNOSTIC_CODE(0x005fcc60, nfs::attrib::GRaceParameters_GetPhotoFinishTexture);
NFS_BIND_CODE(0x005fccc0, nfs::attrib::ReadFloat_5fccc0);
NFS_DIAGNOSTIC_CODE(0x005fccc0, nfs::attrib::ReadFloat_5fccc0);
NFS_BIND_CODE(0x005fcd20, nfs::attrib::GRaceParameters_GetStartTime);
NFS_DIAGNOSTIC_CODE(0x005fcd20, nfs::attrib::GRaceParameters_GetStartTime);
NFS_BIND_CODE(0x005fcd80, nfs::attrib::ReadFloat_5fcd80);
NFS_DIAGNOSTIC_CODE(0x005fcd80, nfs::attrib::ReadFloat_5fcd80);
NFS_BIND_CODE(0x005fcde0, nfs::attrib::ReadWord_5fcde0);
NFS_DIAGNOSTIC_CODE(0x005fcde0, nfs::attrib::ReadWord_5fcde0);

NFS_BIND_CODE(0x005fb340, nfs::attrib::GRaceParameters_GetShortcut);
NFS_DIAGNOSTIC_CODE(0x005fb340, nfs::attrib::GRaceParameters_GetShortcut);
NFS_BIND_CODE(0x005fb3b0, nfs::attrib::ReadLinked_5fb3b0);
NFS_DIAGNOSTIC_CODE(0x005fb3b0, nfs::attrib::ReadLinked_5fb3b0);
NFS_BIND_CODE(0x005fb420, nfs::attrib::ReadString_5fb420);
NFS_DIAGNOSTIC_CODE(0x005fb420, nfs::attrib::ReadString_5fb420);
NFS_BIND_CODE(0x005fb800, nfs::attrib::ReadKey_5fb800);
NFS_DIAGNOSTIC_CODE(0x005fb800, nfs::attrib::ReadKey_5fb800);
NFS_BIND_CODE(0x005fbbd0, nfs::attrib::ReadFlag_5fbbd0);
NFS_DIAGNOSTIC_CODE(0x005fbbd0, nfs::attrib::ReadFlag_5fbbd0);
NFS_BIND_CODE(0x005fbc40, nfs::attrib::ReadFlag_5fbc40);
NFS_DIAGNOSTIC_CODE(0x005fbc40, nfs::attrib::ReadFlag_5fbc40);
NFS_BIND_CODE(0x005fc1f0, nfs::attrib::GRaceParameters_GetIsCollectorsEditionRace);
NFS_DIAGNOSTIC_CODE(0x005fc1f0, nfs::attrib::GRaceParameters_GetIsCollectorsEditionRace);
NFS_BIND_CODE(0x005fc3e0, nfs::attrib::GRaceParameters_GetForceHeatLevel);
NFS_DIAGNOSTIC_CODE(0x005fc3e0, nfs::attrib::GRaceParameters_GetForceHeatLevel);
NFS_BIND_CODE(0x005fce40, nfs::attrib::GRaceParameters_GetActivity);
NFS_DIAGNOSTIC_CODE(0x005fce40, nfs::attrib::GRaceParameters_GetActivity);
NFS_BIND_CODE(0x005fd2d0, nfs::attrib::GRaceParameters_GetOpponentChar);
NFS_DIAGNOSTIC_CODE(0x005fd2d0, nfs::attrib::GRaceParameters_GetOpponentChar);

NFS_BIND_CODE(0x005faab0, nfs::attrib::RegionIndex_5faab0);
NFS_DIAGNOSTIC_CODE(0x005faab0, nfs::attrib::RegionIndex_5faab0);
NFS_BIND_CODE(0x005fac80, nfs::attrib::ReadRecordBit_5fac80);
NFS_DIAGNOSTIC_CODE(0x005fac80, nfs::attrib::ReadRecordBit_5fac80);
NFS_BIND_CODE(0x005faf10, nfs::attrib::ReadFlag_5faf10);
NFS_DIAGNOSTIC_CODE(0x005faf10, nfs::attrib::ReadFlag_5faf10);
NFS_BIND_CODE(0x005fb920, nfs::attrib::GRaceParameters_GetCashValue);
NFS_DIAGNOSTIC_CODE(0x005fb920, nfs::attrib::GRaceParameters_GetCashValue);
NFS_BIND_CODE(0x005fb990, nfs::attrib::ReadWord_5fb990);
NFS_DIAGNOSTIC_CODE(0x005fb990, nfs::attrib::ReadWord_5fb990);
NFS_BIND_CODE(0x005fbb60, nfs::attrib::ReadScalar_5fbb60);
NFS_DIAGNOSTIC_CODE(0x005fbb60, nfs::attrib::ReadScalar_5fbb60);

NFS_BIND_CODE(0x005fa9a0, nfs::attrib::ReadNameHash_5fa9a0);
NFS_DIAGNOSTIC_CODE(0x005fa9a0, nfs::attrib::ReadNameHash_5fa9a0);
NFS_BIND_CODE(0x005fac10, nfs::attrib::ReadBandIndex_5fac10);
NFS_DIAGNOSTIC_CODE(0x005fac10, nfs::attrib::ReadBandIndex_5fac10);
NFS_BIND_CODE(0x005fb4e0, nfs::attrib::ReadStarPrefix_5fb4e0);
NFS_DIAGNOSTIC_CODE(0x005fb4e0, nfs::attrib::ReadStarPrefix_5fb4e0);
NFS_BIND_CODE(0x005fb8b0, nfs::attrib::ReadWord_5fb8b0);
NFS_DIAGNOSTIC_CODE(0x005fb8b0, nfs::attrib::ReadWord_5fb8b0);
NFS_BIND_CODE(0x005fbad0, nfs::attrib::ReadRatio_5fbad0);
NFS_DIAGNOSTIC_CODE(0x005fbad0, nfs::attrib::ReadRatio_5fbad0);
NFS_BIND_CODE(0x005fd240, nfs::attrib::ReadBandIndexOrFlag_5fd240);
NFS_DIAGNOSTIC_CODE(0x005fd240, nfs::attrib::ReadBandIndexOrFlag_5fd240);

NFS_BIND_CODE(0x005fab40, nfs::race::GetEventHash_5fab40);
NFS_DIAGNOSTIC_CODE(0x005fab40, nfs::race::GetEventHash_5fab40);
NFS_BIND_CODE(0x005fb850, nfs::race::GetRaceLengthMeters_5fb850);
NFS_DIAGNOSTIC_CODE(0x005fb850, nfs::race::GetRaceLengthMeters_5fb850);
NFS_BIND_CODE(0x005fba00, nfs::race::GetNumLaps_5fba00);
NFS_DIAGNOSTIC_CODE(0x005fba00, nfs::race::GetNumLaps_5fba00);
NFS_BIND_CODE(0x005fba70, nfs::race::GetEventID_5fba70);
NFS_DIAGNOSTIC_CODE(0x005fba70, nfs::race::GetEventID_5fba70);
NFS_BIND_CODE(0x005fd160, nfs::race::IsAvailable_5fd160);
NFS_DIAGNOSTIC_CODE(0x005fd160, nfs::race::IsAvailable_5fd160);

namespace nfs::race {
attrib::CollectionHandle* NFS_THISCALL RaceParameters::ReadGameplayObject(const RaceParameters* owner) {
    static_assert(offsetof(RaceParameters, attributes) == 0x8);
    return owner->attributes;
}
}  // namespace nfs::race
NFS_BIND_CODE(0x005dcc70, nfs::race::RaceParameters::ReadGameplayObject);
NFS_DIAGNOSTIC_CODE(0x005dcc70, nfs::race::RaceParameters::ReadGameplayObject);
