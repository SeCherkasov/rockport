#pragma once

#include "game/attrib/keys/attrib_stringkey.h"

namespace nfs::attrib {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern StringKey englishSoundKey __asm__("englishSoundKey");
extern StringKey accelTransSoundKey __asm__("accelTransSoundKey");
extern StringKey shiftPatternSoundKey __asm__("shiftPatternSoundKey");
extern StringKey engineAudioKey __asm__("engineAudioKey");
extern StringKey drivetrainSoundKey __asm__("drivetrainSoundKey");
extern StringKey carHitWallSoundKey __asm__("carHitWallSoundKey");
extern StringKey licensedMusicKey __asm__("licensedMusicKey");
extern StringKey sweetenerSoundKey __asm__("sweetenerSoundKey");
extern StringKey audioSystemKey __asm__("audioSystemKey");
extern StringKey musicKey __asm__("musicKey");
extern StringKey turboSfxKey __asm__("turboSfxKey");
extern StringKey skidParamsKey __asm__("skidParamsKey");
extern StringKey mostWantedSoundKey __asm__("mostWantedSoundKey");
extern StringKey sphereShapeKey __asm__("sphereShapeKey");
extern StringKey coneShapeKey __asm__("coneShapeKey");
extern StringKey cylinderShapeKey __asm__("cylinderShapeKey");
extern StringKey tubeShapeKey __asm__("tubeShapeKey");

extern StringKey resetMechanicKey __asm__("resetMechanicKey");
extern StringKey inputMechanicKey __asm__("inputMechanicKey");
extern StringKey audioMechanicKey __asm__("audioMechanicKey");
extern StringKey drawMechanicKey __asm__("drawMechanicKey");
extern StringKey engineMechanicKey __asm__("engineMechanicKey");
extern StringKey effectsMechanicKey __asm__("effectsMechanicKey");
extern StringKey rigidBodyMechanicKey __asm__("rigidBodyMechanicKey");
extern StringKey aiMechanicKey __asm__("aiMechanicKey");
extern StringKey damageMechanicKey __asm__("damageMechanicKey");
extern StringKey suspensionMechanicKey __asm__("suspensionMechanicKey");
#endif

}  // namespace nfs::attrib
