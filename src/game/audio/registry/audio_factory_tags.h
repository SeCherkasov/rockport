#pragma once

#include "core/original.h"
#include "game/audio/registry/audio_factory_tag.h"

namespace nfs::audio::factory_tags {

// Audio vtable queries. Each accepts the object in ECX and returns its
// registered tag address without reading the object.
AudioFactoryTag* NFS_THISCALL CARSFX_DualGinsuEng(void*);
AudioFactoryTag* NFS_THISCALL CARSFX_Shift(void*);
AudioFactoryTag* NFS_THISCALL CARSFX_SingleGinsuEng(void*);
AudioFactoryTag* NFS_THISCALL CARSFX_TrafficEngine(void*);
AudioFactoryTag* NFS_THISCALL CARSFX_TrafficSkids(void*);
AudioFactoryTag* NFS_THISCALL CARSFX_TruckWoosh(void*);
AudioFactoryTag* NFS_THISCALL CSTATE_Base(void*);
AudioFactoryTag* NFS_THISCALL CSTATE_Collision(void*);
AudioFactoryTag* NFS_THISCALL CSTATE_DriveBy(void*);
AudioFactoryTag* NFS_THISCALL CSTATE_Helicopter(void*);
AudioFactoryTag* NFS_THISCALL CSTATE_Main(void*);
AudioFactoryTag* NFS_THISCALL CSTATE_Music(void*);
AudioFactoryTag* NFS_THISCALL CSTATE_WorldObject(void*);
AudioFactoryTag* NFS_THISCALL EAXAITunerCar(void*);
AudioFactoryTag* NFS_THISCALL EAXCar(void*);
AudioFactoryTag* NFS_THISCALL EAXCopCar(void*);
AudioFactoryTag* NFS_THISCALL EAXTrafficCar(void*);
AudioFactoryTag* NFS_THISCALL EAXTruck(void*);
AudioFactoryTag* NFS_THISCALL EAXTunerCar(void*);
AudioFactoryTag* NFS_THISCALL SFX_Common(void*);
AudioFactoryTag* NFS_THISCALL SFXCTL(void*);
AudioFactoryTag* NFS_THISCALL SFXCTL_3DCarPos(void*);
AudioFactoryTag* NFS_THISCALL SFXCTL_3DColPos(void*);
AudioFactoryTag* NFS_THISCALL SFXCTL_3DFountainPos(void*);
AudioFactoryTag* NFS_THISCALL SFXCTL_3DHeliPos(void*);
AudioFactoryTag* NFS_THISCALL SFXCTL_3DLeftWheelPos(void*);
AudioFactoryTag* NFS_THISCALL SFXCTL_3DLeftWindPos(void*);
AudioFactoryTag* NFS_THISCALL SFXCTL_3DMomentPos(void*);
AudioFactoryTag* NFS_THISCALL SFXCTL_3DRearPos(void*);
AudioFactoryTag* NFS_THISCALL SFXCTL_3DRightWheelPos(void*);
AudioFactoryTag* NFS_THISCALL SFXCTL_3DRightWindPos(void*);
AudioFactoryTag* NFS_THISCALL SFXCTL_3DScrapePos(void*);
AudioFactoryTag* NFS_THISCALL SFXCTL_3DTrafficPos(void*);
AudioFactoryTag* NFS_THISCALL SFXCTL_3DTrailerPos(void*);
AudioFactoryTag* NFS_THISCALL SFXCTL_3DVoiceActorPos(void*);
AudioFactoryTag* NFS_THISCALL SFXCTL_3DWooshPos(void*);
AudioFactoryTag* NFS_THISCALL SFXCTL_AccelTrans(void*);
AudioFactoryTag* NFS_THISCALL SFXCTL_AIPhysics(void*);
AudioFactoryTag* NFS_THISCALL SFXCTL_AIShifting(void*);
AudioFactoryTag* NFS_THISCALL SFXCTL_GameState(void*);
AudioFactoryTag* NFS_THISCALL SFXCTL_Helicopter(void*);
AudioFactoryTag* NFS_THISCALL SFXCTL_HybridMotor(void*);
AudioFactoryTag* NFS_THISCALL SFXCTL_Pathfinder(void*);
AudioFactoryTag* NFS_THISCALL SFXCTL_Physics(void*);
AudioFactoryTag* NFS_THISCALL SFXCTL_Shifting(void*);
AudioFactoryTag* NFS_THISCALL SFXCTL_TruckPhysics(void*);
AudioFactoryTag* NFS_THISCALL SFXCTL_Tunnel(void*);
AudioFactoryTag* NFS_THISCALL SFXCTL_Wheel(void*);
AudioFactoryTag* NFS_THISCALL SFXObj_Ambience(void*);
AudioFactoryTag* NFS_THISCALL SFXObj_Collision(void*);
AudioFactoryTag* NFS_THISCALL SFXObj_FEHUD(void*);
AudioFactoryTag* NFS_THISCALL SFXObj_MomentStrm(void*);
AudioFactoryTag* NFS_THISCALL SFXObj_Movies(void*);
AudioFactoryTag* NFS_THISCALL SFXObj_NISStream(void*);
AudioFactoryTag* NFS_THISCALL SFXObj_Pathfinder(void*);
AudioFactoryTag* NFS_THISCALL SFXObj_PFEATrax(void*);
AudioFactoryTag* NFS_THISCALL SFXObj_Reverb(void*);
AudioFactoryTag* NFS_THISCALL SFXObj_Speech(void*);
AudioFactoryTag* NFS_THISCALL SFXObj_Woosh(void*);
AudioFactoryTag* NFS_THISCALL SFXObj_WorldObject(void*);
AudioFactoryTag* NFS_THISCALL SndBase(void*);

}  // namespace nfs::audio::factory_tags
