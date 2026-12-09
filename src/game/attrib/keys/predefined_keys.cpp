#include "core/original_data/shared/text_tokens.h"
#include "game/attrib/keys/attrib_stringkey.h"
#include "game/attrib/keys/predefined_keys.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "game/hash/original_data/objects.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::attrib {

namespace {

inline StringKey* ResolvePredefinedKey(StringKey* key) {
    return key;
}

template <class Location>
StringKey* ResolvePredefinedKey(Location key) {
    return reinterpret_cast<StringKey*>(key.Address());
}

}  // namespace

// Registration boundaries select storage and text; StringKey owns the format
// and the ordered publication shared by audio and vehicle-mechanic keys.
template <auto Record, auto Name>
unsigned InitializePredefinedKey() {
    auto* const key = ResolvePredefinedKey(Record);
    const auto* const name = reinterpret_cast<const char*>(Name.Address());
    return key->InitializeStringHashes(name);
}

}  // namespace nfs::attrib

#define NFS_PREDEFINED_KEY(name, stock) (&::nfs::attrib::name)

// EngineAudio
NFS_BIND_CODE(0x008852b0, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(engineAudioKey, bss_00912220), NFS_COPY_LOCATION(rdata_00897994)>);
NFS_DIAGNOSTIC_CODE(0x008852b0, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(engineAudioKey, bss_00912220), NFS_COPY_LOCATION(rdata_00897994)>);
// AudioSystem
NFS_BIND_CODE(0x008852f0, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(audioSystemKey, bss_00912388), NFS_COPY_LOCATION(rdata_008979A0)>);
NFS_DIAGNOSTIC_CODE(0x008852f0, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(audioSystemKey, bss_00912388), NFS_COPY_LOCATION(rdata_008979A0)>);
// MostWanted
NFS_BIND_CODE(0x00885330, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(mostWantedSoundKey, bss_00912830), NFS_COPY_LOCATION(rdata_008979AC)>);
NFS_DIAGNOSTIC_CODE(0x00885330, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(mostWantedSoundKey, bss_00912830), NFS_COPY_LOCATION(rdata_008979AC)>);
// Drivetrain
NFS_BIND_CODE(0x00885370, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(drivetrainSoundKey, bss_00912230), NFS_COPY_LOCATION(rdata_008979B8)>);
NFS_DIAGNOSTIC_CODE(0x00885370, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(drivetrainSoundKey, bss_00912230), NFS_COPY_LOCATION(rdata_008979B8)>);
// SkidParams
NFS_BIND_CODE(0x008853b0, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(skidParamsKey, bss_00912818), NFS_COPY_LOCATION(rdata_008979C4)>);
NFS_DIAGNOSTIC_CODE(0x008853b0, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(skidParamsKey, bss_00912818), NFS_COPY_LOCATION(rdata_008979C4)>);
// TurboSFX
NFS_BIND_CODE(0x008853f0, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(turboSfxKey, bss_009123B0), NFS_COPY_LOCATION(rdata_008979D0)>);
NFS_DIAGNOSTIC_CODE(0x008853f0, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(turboSfxKey, bss_009123B0), NFS_COPY_LOCATION(rdata_008979D0)>);
// AccelTrans
NFS_BIND_CODE(0x00885430, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(accelTransSoundKey, bss_00912200), NFS_COPY_LOCATION(rdata_008979DC)>);
NFS_DIAGNOSTIC_CODE(0x00885430, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(accelTransSoundKey, bss_00912200), NFS_COPY_LOCATION(rdata_008979DC)>);
// ShiftPattern
NFS_BIND_CODE(0x00885470, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(shiftPatternSoundKey, bss_00912210), NFS_COPY_LOCATION(rdata_008979E8)>);
NFS_DIAGNOSTIC_CODE(0x00885470, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(shiftPatternSoundKey, bss_00912210), NFS_COPY_LOCATION(rdata_008979E8)>);
// Sweetener
NFS_BIND_CODE(0x008854b0, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(sweetenerSoundKey, bss_00912260), NFS_COPY_LOCATION(rdata_008979F8)>);
NFS_DIAGNOSTIC_CODE(0x008854b0, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(sweetenerSoundKey, bss_00912260), NFS_COPY_LOCATION(rdata_008979F8)>);
// English
NFS_BIND_CODE(0x008854f0, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(englishSoundKey, bss_009121F0), NFS_COPY_LOCATION(englishLanguageName)>);
NFS_DIAGNOSTIC_CODE(0x008854f0, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(englishSoundKey, bss_009121F0), NFS_COPY_LOCATION(englishLanguageName)>);
// CarHitWall
NFS_BIND_CODE(0x00885530, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(carHitWallSoundKey, bss_00912240), NFS_COPY_LOCATION(rdata_00897A0C)>);
NFS_DIAGNOSTIC_CODE(0x00885530, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(carHitWallSoundKey, bss_00912240), NFS_COPY_LOCATION(rdata_00897A0C)>);
// LicensedMusic
NFS_BIND_CODE(0x00885570, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(licensedMusicKey, bss_00912250), NFS_COPY_LOCATION(rdata_00897A18)>);
NFS_DIAGNOSTIC_CODE(0x00885570, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(licensedMusicKey, bss_00912250), NFS_COPY_LOCATION(rdata_00897A18)>);
// Music
NFS_BIND_CODE(0x008855b0, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(musicKey, bss_009123A0), NFS_COPY_LOCATION(rdata_00897A28)>);
NFS_DIAGNOSTIC_CODE(0x008855b0, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(musicKey, bss_009123A0), NFS_COPY_LOCATION(rdata_00897A28)>);
// CYLINDER
NFS_BIND_CODE(0x00887770, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(cylinderShapeKey, bss_0092C550), NFS_COPY_LOCATION(rdata_008AAA90)>);
NFS_DIAGNOSTIC_CODE(0x00887770, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(cylinderShapeKey, bss_0092C550), NFS_COPY_LOCATION(rdata_008AAA90)>);
// TUBE
NFS_BIND_CODE(0x008877b0, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(tubeShapeKey, bss_0092C628), NFS_COPY_LOCATION(rdata_008AAA9C)>);
NFS_DIAGNOSTIC_CODE(0x008877b0, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(tubeShapeKey, bss_0092C628), NFS_COPY_LOCATION(rdata_008AAA9C)>);
// CONE
NFS_BIND_CODE(0x008877f0, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(coneShapeKey, bss_0092C540), NFS_COPY_LOCATION(rdata_008AAAA4)>);
NFS_DIAGNOSTIC_CODE(0x008877f0, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(coneShapeKey, bss_0092C540), NFS_COPY_LOCATION(rdata_008AAAA4)>);
// SPHERE
NFS_BIND_CODE(0x00887830, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(sphereShapeKey, bss_0092C518), NFS_COPY_LOCATION(sphereShapeToken)>);
NFS_DIAGNOSTIC_CODE(0x00887830, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(sphereShapeKey, bss_0092C518), NFS_COPY_LOCATION(sphereShapeToken)>);
// BEHAVIOR_MECHANIC_AI
NFS_BIND_CODE(0x00887950, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(aiMechanicKey, bss_0092C5E8), NFS_COPY_LOCATION(rdata_008AAABC)>);
NFS_DIAGNOSTIC_CODE(0x00887950, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(aiMechanicKey, bss_0092C5E8), NFS_COPY_LOCATION(rdata_008AAABC)>);
// BEHAVIOR_MECHANIC_RIGIDBODY
NFS_BIND_CODE(0x00887990, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(rigidBodyMechanicKey, bss_0092C5D8), NFS_COPY_LOCATION(rdata_008AAAD4)>);
NFS_DIAGNOSTIC_CODE(0x00887990, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(rigidBodyMechanicKey, bss_0092C5D8), NFS_COPY_LOCATION(rdata_008AAAD4)>);
// BEHAVIOR_MECHANIC_INPUT
NFS_BIND_CODE(0x008879d0, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(inputMechanicKey, bss_009261B0), NFS_COPY_LOCATION(rdata_008AAAF0)>);
NFS_DIAGNOSTIC_CODE(0x008879d0, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(inputMechanicKey, bss_009261B0), NFS_COPY_LOCATION(rdata_008AAAF0)>);
// BEHAVIOR_MECHANIC_SUSPENSION
NFS_BIND_CODE(0x00887a10, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(suspensionMechanicKey, bss_0092C650), NFS_COPY_LOCATION(rdata_008AAB08)>);
NFS_DIAGNOSTIC_CODE(0x00887a10, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(suspensionMechanicKey, bss_0092C650), NFS_COPY_LOCATION(rdata_008AAB08)>);
// BEHAVIOR_MECHANIC_ENGINE
NFS_BIND_CODE(0x00887a50, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(engineMechanicKey, bss_0092C598), NFS_COPY_LOCATION(rdata_008AAB28)>);
NFS_DIAGNOSTIC_CODE(0x00887a50, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(engineMechanicKey, bss_0092C598), NFS_COPY_LOCATION(rdata_008AAB28)>);
// BEHAVIOR_MECHANIC_DAMAGE
NFS_BIND_CODE(0x00887a90, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(damageMechanicKey, bss_0092C610), NFS_COPY_LOCATION(rdata_008AAB44)>);
NFS_DIAGNOSTIC_CODE(0x00887a90, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(damageMechanicKey, bss_0092C610), NFS_COPY_LOCATION(rdata_008AAB44)>);
// BEHAVIOR_MECHANIC_DRAW
NFS_BIND_CODE(0x00887ad0, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(drawMechanicKey, bss_0092C588), NFS_COPY_LOCATION(rdata_008AAB60)>);
NFS_DIAGNOSTIC_CODE(0x00887ad0, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(drawMechanicKey, bss_0092C588), NFS_COPY_LOCATION(rdata_008AAB60)>);
// BEHAVIOR_MECHANIC_AUDIO
NFS_BIND_CODE(0x00887b10, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(audioMechanicKey, bss_0092C560), NFS_COPY_LOCATION(rdata_008AAB78)>);
NFS_DIAGNOSTIC_CODE(0x00887b10, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(audioMechanicKey, bss_0092C560), NFS_COPY_LOCATION(rdata_008AAB78)>);
// BEHAVIOR_MECHANIC_EFFECTS
NFS_BIND_CODE(0x00887b50, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(effectsMechanicKey, bss_0092C5C8), NFS_COPY_LOCATION(rdata_008AAB90)>);
NFS_DIAGNOSTIC_CODE(0x00887b50, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(effectsMechanicKey, bss_0092C5C8), NFS_COPY_LOCATION(rdata_008AAB90)>);
// BEHAVIOR_MECHANIC_RESET
NFS_BIND_CODE(0x00887b90, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(resetMechanicKey, bss_00926188), NFS_COPY_LOCATION(rdata_008AABAC)>);
NFS_DIAGNOSTIC_CODE(0x00887b90, nfs::attrib::InitializePredefinedKey<NFS_PREDEFINED_KEY(resetMechanicKey, bss_00926188), NFS_COPY_LOCATION(rdata_008AABAC)>);

#undef NFS_PREDEFINED_KEY
