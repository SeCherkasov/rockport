#include "game/audio/registry/audio_factory_tags.h"
#include "game/audio/registry/vehicle_sound_factories.h"

#include "core/hook.h"
#include "core/original_data/copy.h"
#include "game/audio/original_data/objects.h"
#include "game/audio/vehicle/eax_car_factory_descriptor.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <type_traits>

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace nfs::copy {

NFS_COPY_CODE(4995120);
NFS_COPY_CODE(4995872);
NFS_COPY_CODE(4996240);
NFS_COPY_CODE(4955408);
NFS_COPY_CODE(4955744);

}  // namespace nfs::copy

namespace nfs::audio {
constinit VehicleSoundFactorySet vehicleSoundFactories{
    {{0, 3, 0}, copy::rdata_00896700.field_00, &eaxCarFactoryDescriptor.tag, &copy::nfs_code_4995120},
    {{0, 4, 0}, copy::rdata_008966F4.field_00, &vehicleSoundFactories.aiTuner.tag, &copy::nfs_code_4995872},
    {{0, 12, 0}, copy::rdata_008966E8.field_00, &vehicleSoundFactories.aiTuner.tag, &copy::nfs_code_4996240},
    {{0, 5, 0}, copy::rdata_008966D8.field_00, &copy::data_008EF9A8.factoryTag, &copy::nfs_code_4955408},
    {{0, 2, 0}, copy::rdata_008966CC, &eaxCarFactoryDescriptor.tag, &copy::nfs_code_4955744},
};

}  // namespace nfs::audio
#endif

namespace nfs::audio::factory_tags {

// The adjacent native table query returns the class name stored in the
// descriptor tail. It is independent of the receiving object and of tag identity.
template <auto& Descriptor>
const char* NFS_THISCALL ReadClassName(const void*) {
    static_assert(offsetof(std::remove_reference_t<decltype(Descriptor)>, field_00) == 0);
    if constexpr (std::is_array_v<decltype(Descriptor.field_00)>) {
        return static_cast<const char*>(Descriptor.field_00[0]);
    } else {
        return static_cast<const char*>(Descriptor.field_00);
    }
}

AudioFactoryTag* NFS_THISCALL CARSFX_DualGinsuEng(void*) { return &::nfs::copy::data_008EFB4C; }
AudioFactoryTag* NFS_THISCALL CARSFX_Shift(void*) { return &::nfs::copy::data_008EFA54; }
AudioFactoryTag* NFS_THISCALL CARSFX_SingleGinsuEng(void*) { return &::nfs::copy::data_008EFB3C; }
AudioFactoryTag* NFS_THISCALL CARSFX_TrafficEngine(void*) { return &::nfs::copy::data_008EFC0C; }
AudioFactoryTag* NFS_THISCALL CARSFX_TrafficSkids(void*) { return &::nfs::copy::data_008EFB0C; }
AudioFactoryTag* NFS_THISCALL CARSFX_TruckWoosh(void*) { return &::nfs::copy::data_008EFDE4; }
AudioFactoryTag* NFS_THISCALL CSTATE_Base(void*) { return &::nfs::copy::data_008EF9A8.factoryTag; }
AudioFactoryTag* NFS_THISCALL CSTATE_Collision(void*) { return &::nfs::copy::data_008EF9C4; }
AudioFactoryTag* NFS_THISCALL CSTATE_DriveBy(void*) { return &::nfs::copy::data_008EF9E4; }
AudioFactoryTag* NFS_THISCALL CSTATE_Helicopter(void*) { return &::nfs::copy::data_008EFA04; }
AudioFactoryTag* NFS_THISCALL CSTATE_Main(void*) { return &::nfs::copy::data_008EF9D4; }
AudioFactoryTag* NFS_THISCALL CSTATE_Music(void*) { return &::nfs::copy::data_008EF9F4; }
AudioFactoryTag* NFS_THISCALL CSTATE_WorldObject(void*) { return &::nfs::copy::data_008EFA28; }
AudioFactoryTag* NFS_THISCALL EAXAITunerCar(void*) { return &GetVehicleSoundFactories().aiTuner.tag; }
AudioFactoryTag* NFS_THISCALL EAXCar(void*) { return &GetEaxCarFactoryDescriptor().tag; }
const char* NFS_THISCALL EAXCarClassName(const void*) { return GetEaxCarFactoryDescriptor().className; }
AudioFactoryTag* NFS_THISCALL EAXCopCar(void*) { return &GetVehicleSoundFactories().police.tag; }
AudioFactoryTag* NFS_THISCALL EAXTrafficCar(void*) { return &GetVehicleSoundFactories().traffic.tag; }
AudioFactoryTag* NFS_THISCALL EAXTruck(void*) { return &GetVehicleSoundFactories().truck.tag; }
AudioFactoryTag* NFS_THISCALL EAXTunerCar(void*) { return &GetVehicleSoundFactories().tuner.tag; }

template <VehicleSoundFactoryDescriptor VehicleSoundFactorySet::*Member>
const char* NFS_THISCALL ReadVehicleClassName(const void*) {
    return (GetVehicleSoundFactories().*Member).className;
}

AudioFactoryTag* NFS_THISCALL SFX_Common(void*) { return &::nfs::copy::data_008EFA40; }
AudioFactoryTag* NFS_THISCALL SFXCTL(void*) { return &::nfs::copy::data_008EE66C.factoryTag; }
AudioFactoryTag* NFS_THISCALL SFXCTL_3DCarPos(void*) { return &::nfs::copy::data_008EE7C0; }
AudioFactoryTag* NFS_THISCALL SFXCTL_3DColPos(void*) { return &::nfs::copy::data_008EE7A0; }
AudioFactoryTag* NFS_THISCALL SFXCTL_3DFountainPos(void*) { return &::nfs::copy::data_008EFDB4; }
AudioFactoryTag* NFS_THISCALL SFXCTL_3DHeliPos(void*) { return &::nfs::copy::data_008EEA88; }
AudioFactoryTag* NFS_THISCALL SFXCTL_3DLeftWheelPos(void*) { return &::nfs::copy::data_008EFAFC; }
AudioFactoryTag* NFS_THISCALL SFXCTL_3DLeftWindPos(void*) { return &::nfs::copy::data_008EFA9C; }
AudioFactoryTag* NFS_THISCALL SFXCTL_3DMomentPos(void*) { return &::nfs::copy::data_008EFDA4; }
AudioFactoryTag* NFS_THISCALL SFXCTL_3DRearPos(void*) { return &::nfs::copy::data_008EFA14; }
AudioFactoryTag* NFS_THISCALL SFXCTL_3DRightWheelPos(void*) { return &::nfs::copy::data_008EFAEC; }
AudioFactoryTag* NFS_THISCALL SFXCTL_3DRightWindPos(void*) { return &::nfs::copy::data_008EFAAC; }
AudioFactoryTag* NFS_THISCALL SFXCTL_3DScrapePos(void*) { return &::nfs::copy::data_008EE7B0; }
AudioFactoryTag* NFS_THISCALL SFXCTL_3DTrafficPos(void*) { return &::nfs::copy::data_008EFC1C; }
AudioFactoryTag* NFS_THISCALL SFXCTL_3DTrailerPos(void*) { return &::nfs::copy::data_008EFDF4; }
AudioFactoryTag* NFS_THISCALL SFXCTL_3DVoiceActorPos(void*) { return &::nfs::copy::data_008EFBDC; }
AudioFactoryTag* NFS_THISCALL SFXCTL_3DWooshPos(void*) { return &::nfs::copy::data_008EFBAC; }
AudioFactoryTag* NFS_THISCALL SFXCTL_AccelTrans(void*) { return &::nfs::copy::data_008EE704; }
AudioFactoryTag* NFS_THISCALL SFXCTL_AIPhysics(void*) { return &::nfs::copy::data_008EE728.factoryTag; }
AudioFactoryTag* NFS_THISCALL SFXCTL_AIShifting(void*) { return &::nfs::copy::data_008EE6CC.factoryTag; }
AudioFactoryTag* NFS_THISCALL SFXCTL_GameState(void*) { return &::nfs::copy::data_008EE780; }
AudioFactoryTag* NFS_THISCALL SFXCTL_Helicopter(void*) { return &::nfs::copy::data_008EEA98; }
AudioFactoryTag* NFS_THISCALL SFXCTL_HybridMotor(void*) { return &::nfs::copy::data_008EE714; }
AudioFactoryTag* NFS_THISCALL SFXCTL_Pathfinder(void*) { return &::nfs::copy::data_008EE7D8; }
AudioFactoryTag* NFS_THISCALL SFXCTL_Physics(void*) { return &::nfs::copy::data_008EE724; }
AudioFactoryTag* NFS_THISCALL SFXCTL_Shifting(void*) { return &::nfs::copy::data_008EE6C8; }
AudioFactoryTag* NFS_THISCALL SFXCTL_TruckPhysics(void*) { return &::nfs::copy::data_008EE744; }
AudioFactoryTag* NFS_THISCALL SFXCTL_Tunnel(void*) { return &::nfs::copy::data_008EE754; }
AudioFactoryTag* NFS_THISCALL SFXCTL_Wheel(void*) { return &::nfs::copy::data_008EE698; }
AudioFactoryTag* NFS_THISCALL SFXObj_Ambience(void*) { return &::nfs::copy::data_008EFBBC; }
AudioFactoryTag* NFS_THISCALL SFXObj_Collision(void*) { return &::nfs::copy::data_008EFB8C; }
AudioFactoryTag* NFS_THISCALL SFXObj_FEHUD(void*) { return &::nfs::copy::data_008EFBFC; }
AudioFactoryTag* NFS_THISCALL SFXObj_MomentStrm(void*) { return &::nfs::copy::data_008EFD94; }
AudioFactoryTag* NFS_THISCALL SFXObj_Movies(void*) { return &::nfs::copy::data_008EFBE0.factoryTag; }
AudioFactoryTag* NFS_THISCALL SFXObj_NISStream(void*) { return &::nfs::copy::data_008EFD84; }
AudioFactoryTag* NFS_THISCALL SFXObj_Pathfinder(void*) { return &::nfs::copy::data_008EFD04.factoryTag; }
AudioFactoryTag* NFS_THISCALL SFXObj_PFEATrax(void*) { return &::nfs::copy::data_008EFD58; }
AudioFactoryTag* NFS_THISCALL SFXObj_Reverb(void*) { return &::nfs::copy::data_008EFC80; }
AudioFactoryTag* NFS_THISCALL SFXObj_Speech(void*) { return &::nfs::copy::data_008EFBCC; }
AudioFactoryTag* NFS_THISCALL SFXObj_Woosh(void*) { return &::nfs::copy::data_008EFB9C; }
AudioFactoryTag* NFS_THISCALL SFXObj_WorldObject(void*) { return &::nfs::copy::data_008EFDC4; }
AudioFactoryTag* NFS_THISCALL SndBase(void*) { return &::nfs::copy::data_008EF998.factoryTag; }

}  // namespace nfs::audio::factory_tags

NFS_BIND_CODE(0x004af9f0, nfs::audio::factory_tags::EAXAITunerCar);
NFS_DIAGNOSTIC_CODE(0x004af9f0, nfs::audio::factory_tags::EAXAITunerCar);
NFS_BIND_CODE(0x004afa80, nfs::audio::factory_tags::EAXCopCar);
NFS_DIAGNOSTIC_CODE(0x004afa80, nfs::audio::factory_tags::EAXCopCar);
NFS_BIND_CODE(0x004afaa0, nfs::audio::factory_tags::EAXTruck);
NFS_DIAGNOSTIC_CODE(0x004afaa0, nfs::audio::factory_tags::EAXTruck);
NFS_BIND_CODE(0x004afac0, nfs::audio::factory_tags::EAXTrafficCar);
NFS_DIAGNOSTIC_CODE(0x004afac0, nfs::audio::factory_tags::EAXTrafficCar);
NFS_BIND_CODE(0x004afb70, nfs::audio::factory_tags::EAXTunerCar);
NFS_DIAGNOSTIC_CODE(0x004afb70, nfs::audio::factory_tags::EAXTunerCar);
NFS_BIND_CODE(0x004b3260, nfs::audio::factory_tags::SFXCTL);
NFS_DIAGNOSTIC_CODE(0x004b3260, nfs::audio::factory_tags::SFXCTL);
NFS_BIND_CODE(0x004b3370, nfs::audio::factory_tags::SFXCTL_Wheel);
NFS_DIAGNOSTIC_CODE(0x004b3370, nfs::audio::factory_tags::SFXCTL_Wheel);
NFS_BIND_CODE(0x004b3540, nfs::audio::factory_tags::SFXCTL_Shifting);
NFS_DIAGNOSTIC_CODE(0x004b3540, nfs::audio::factory_tags::SFXCTL_Shifting);
NFS_BIND_CODE(0x004b3950, nfs::audio::factory_tags::SFXCTL_AIShifting);
NFS_DIAGNOSTIC_CODE(0x004b3950, nfs::audio::factory_tags::SFXCTL_AIShifting);
NFS_BIND_CODE(0x004b4630, nfs::audio::factory_tags::SFXCTL_AccelTrans);
NFS_DIAGNOSTIC_CODE(0x004b4630, nfs::audio::factory_tags::SFXCTL_AccelTrans);
NFS_BIND_CODE(0x004b4a00, nfs::audio::factory_tags::SFXCTL_HybridMotor);
NFS_DIAGNOSTIC_CODE(0x004b4a00, nfs::audio::factory_tags::SFXCTL_HybridMotor);
NFS_BIND_CODE(0x004b4e20, nfs::audio::factory_tags::SFXCTL_Physics);
NFS_DIAGNOSTIC_CODE(0x004b4e20, nfs::audio::factory_tags::SFXCTL_Physics);
NFS_BIND_CODE(0x004b4f70, nfs::audio::factory_tags::SFXCTL_AIPhysics);
NFS_DIAGNOSTIC_CODE(0x004b4f70, nfs::audio::factory_tags::SFXCTL_AIPhysics);
NFS_BIND_CODE(0x004b53d0, nfs::audio::factory_tags::SFXCTL_TruckPhysics);
NFS_DIAGNOSTIC_CODE(0x004b53d0, nfs::audio::factory_tags::SFXCTL_TruckPhysics);
NFS_BIND_CODE(0x004b5420, nfs::audio::factory_tags::SFXCTL_Tunnel);
NFS_DIAGNOSTIC_CODE(0x004b5420, nfs::audio::factory_tags::SFXCTL_Tunnel);
NFS_BIND_CODE(0x004b5c30, nfs::audio::factory_tags::SFXCTL_GameState);
NFS_DIAGNOSTIC_CODE(0x004b5c30, nfs::audio::factory_tags::SFXCTL_GameState);
NFS_BIND_CODE(0x004b5cd0, nfs::audio::factory_tags::SFXCTL_3DColPos);
NFS_DIAGNOSTIC_CODE(0x004b5cd0, nfs::audio::factory_tags::SFXCTL_3DColPos);
NFS_BIND_CODE(0x004b5cf0, nfs::audio::factory_tags::SFXCTL_3DScrapePos);
NFS_DIAGNOSTIC_CODE(0x004b5cf0, nfs::audio::factory_tags::SFXCTL_3DScrapePos);
NFS_BIND_CODE(0x004b5d10, nfs::audio::factory_tags::SFXCTL_3DCarPos);
NFS_DIAGNOSTIC_CODE(0x004b5d10, nfs::audio::factory_tags::SFXCTL_3DCarPos);
NFS_BIND_CODE(0x004b6220, nfs::audio::factory_tags::SFXCTL_Pathfinder);
NFS_DIAGNOSTIC_CODE(0x004b6220, nfs::audio::factory_tags::SFXCTL_Pathfinder);
NFS_BIND_CODE(0x004b6740, nfs::audio::factory_tags::SFXCTL_3DHeliPos);
NFS_DIAGNOSTIC_CODE(0x004b6740, nfs::audio::factory_tags::SFXCTL_3DHeliPos);
NFS_BIND_CODE(0x004b6760, nfs::audio::factory_tags::SFXCTL_Helicopter);
NFS_DIAGNOSTIC_CODE(0x004b6760, nfs::audio::factory_tags::SFXCTL_Helicopter);
NFS_BIND_CODE(0x004d59d0, nfs::audio::factory_tags::EAXCar);
NFS_DIAGNOSTIC_CODE(0x004d59d0, nfs::audio::factory_tags::EAXCar);
NFS_BIND_CODE(0x004d61c0, nfs::audio::factory_tags::SndBase);
NFS_DIAGNOSTIC_CODE(0x004d61c0, nfs::audio::factory_tags::SndBase);
NFS_BIND_CODE(0x004d8ea0, nfs::audio::factory_tags::CSTATE_Base);
NFS_DIAGNOSTIC_CODE(0x004d8ea0, nfs::audio::factory_tags::CSTATE_Base);
NFS_BIND_CODE(0x004d9330, nfs::audio::factory_tags::CSTATE_Collision);
NFS_DIAGNOSTIC_CODE(0x004d9330, nfs::audio::factory_tags::CSTATE_Collision);
NFS_BIND_CODE(0x004d9390, nfs::audio::factory_tags::CSTATE_Main);
NFS_DIAGNOSTIC_CODE(0x004d9390, nfs::audio::factory_tags::CSTATE_Main);
NFS_BIND_CODE(0x004d93b0, nfs::audio::factory_tags::CSTATE_DriveBy);
NFS_DIAGNOSTIC_CODE(0x004d93b0, nfs::audio::factory_tags::CSTATE_DriveBy);
NFS_BIND_CODE(0x004d9410, nfs::audio::factory_tags::CSTATE_Music);
NFS_DIAGNOSTIC_CODE(0x004d9410, nfs::audio::factory_tags::CSTATE_Music);
NFS_BIND_CODE(0x004d9430, nfs::audio::factory_tags::CSTATE_Helicopter);
NFS_DIAGNOSTIC_CODE(0x004d9430, nfs::audio::factory_tags::CSTATE_Helicopter);
NFS_BIND_CODE(0x004d9780, nfs::audio::factory_tags::SFXCTL_3DRearPos);
NFS_DIAGNOSTIC_CODE(0x004d9780, nfs::audio::factory_tags::SFXCTL_3DRearPos);
NFS_BIND_CODE(0x004d9d70, nfs::audio::factory_tags::CSTATE_WorldObject);
NFS_DIAGNOSTIC_CODE(0x004d9d70, nfs::audio::factory_tags::CSTATE_WorldObject);
NFS_BIND_CODE(0x004d9e90, nfs::audio::factory_tags::SFX_Common);
NFS_DIAGNOSTIC_CODE(0x004d9e90, nfs::audio::factory_tags::SFX_Common);
NFS_BIND_CODE(0x004d9f40, nfs::audio::factory_tags::CARSFX_Shift);
NFS_DIAGNOSTIC_CODE(0x004d9f40, nfs::audio::factory_tags::CARSFX_Shift);
NFS_BIND_CODE(0x004db1a0, nfs::audio::factory_tags::SFXCTL_3DLeftWindPos);
NFS_DIAGNOSTIC_CODE(0x004db1a0, nfs::audio::factory_tags::SFXCTL_3DLeftWindPos);
NFS_BIND_CODE(0x004db260, nfs::audio::factory_tags::SFXCTL_3DRightWindPos);
NFS_DIAGNOSTIC_CODE(0x004db260, nfs::audio::factory_tags::SFXCTL_3DRightWindPos);
NFS_BIND_CODE(0x004dbf50, nfs::audio::factory_tags::SFXCTL_3DRightWheelPos);
NFS_DIAGNOSTIC_CODE(0x004dbf50, nfs::audio::factory_tags::SFXCTL_3DRightWheelPos);
NFS_BIND_CODE(0x004dc010, nfs::audio::factory_tags::SFXCTL_3DLeftWheelPos);
NFS_DIAGNOSTIC_CODE(0x004dc010, nfs::audio::factory_tags::SFXCTL_3DLeftWheelPos);
NFS_BIND_CODE(0x004dc0d0, nfs::audio::factory_tags::CARSFX_TrafficSkids);
NFS_DIAGNOSTIC_CODE(0x004dc0d0, nfs::audio::factory_tags::CARSFX_TrafficSkids);
NFS_BIND_CODE(0x004dc770, nfs::audio::factory_tags::CARSFX_SingleGinsuEng);
NFS_DIAGNOSTIC_CODE(0x004dc770, nfs::audio::factory_tags::CARSFX_SingleGinsuEng);
NFS_BIND_CODE(0x004dc790, nfs::audio::factory_tags::CARSFX_DualGinsuEng);
NFS_DIAGNOSTIC_CODE(0x004dc790, nfs::audio::factory_tags::CARSFX_DualGinsuEng);
NFS_BIND_CODE(0x004dd2c0, nfs::audio::factory_tags::SFXObj_Collision);
NFS_DIAGNOSTIC_CODE(0x004dd2c0, nfs::audio::factory_tags::SFXObj_Collision);
NFS_BIND_CODE(0x004dd520, nfs::audio::factory_tags::SFXObj_Woosh);
NFS_DIAGNOSTIC_CODE(0x004dd520, nfs::audio::factory_tags::SFXObj_Woosh);
NFS_BIND_CODE(0x004dda10, nfs::audio::factory_tags::SFXCTL_3DWooshPos);
NFS_DIAGNOSTIC_CODE(0x004dda10, nfs::audio::factory_tags::SFXCTL_3DWooshPos);
NFS_BIND_CODE(0x004ddad0, nfs::audio::factory_tags::SFXObj_Ambience);
NFS_DIAGNOSTIC_CODE(0x004ddad0, nfs::audio::factory_tags::SFXObj_Ambience);
NFS_BIND_CODE(0x004ddb40, nfs::audio::factory_tags::SFXObj_Speech);
NFS_DIAGNOSTIC_CODE(0x004ddb40, nfs::audio::factory_tags::SFXObj_Speech);
NFS_BIND_CODE(0x004ddd00, nfs::audio::factory_tags::SFXCTL_3DVoiceActorPos);
NFS_DIAGNOSTIC_CODE(0x004ddd00, nfs::audio::factory_tags::SFXCTL_3DVoiceActorPos);
NFS_BIND_CODE(0x004ddd50, nfs::audio::factory_tags::SFXObj_Movies);
NFS_DIAGNOSTIC_CODE(0x004ddd50, nfs::audio::factory_tags::SFXObj_Movies);
NFS_BIND_CODE(0x004ddd80, nfs::audio::factory_tags::SFXObj_FEHUD);
NFS_DIAGNOSTIC_CODE(0x004ddd80, nfs::audio::factory_tags::SFXObj_FEHUD);
NFS_BIND_CODE(0x004dde50, nfs::audio::factory_tags::CARSFX_TrafficEngine);
NFS_DIAGNOSTIC_CODE(0x004dde50, nfs::audio::factory_tags::CARSFX_TrafficEngine);
NFS_BIND_CODE(0x004de030, nfs::audio::factory_tags::SFXCTL_3DTrafficPos);
NFS_DIAGNOSTIC_CODE(0x004de030, nfs::audio::factory_tags::SFXCTL_3DTrafficPos);
NFS_BIND_CODE(0x004de9f0, nfs::audio::factory_tags::SFXObj_Reverb);
NFS_DIAGNOSTIC_CODE(0x004de9f0, nfs::audio::factory_tags::SFXObj_Reverb);
NFS_BIND_CODE(0x004df030, nfs::audio::factory_tags::SFXObj_Pathfinder);
NFS_DIAGNOSTIC_CODE(0x004df030, nfs::audio::factory_tags::SFXObj_Pathfinder);
NFS_BIND_CODE(0x004df090, nfs::audio::factory_tags::SFXObj_PFEATrax);
NFS_DIAGNOSTIC_CODE(0x004df090, nfs::audio::factory_tags::SFXObj_PFEATrax);
NFS_BIND_CODE(0x004dfe10, nfs::audio::factory_tags::SFXObj_NISStream);
NFS_DIAGNOSTIC_CODE(0x004dfe10, nfs::audio::factory_tags::SFXObj_NISStream);
NFS_BIND_CODE(0x004e0a10, nfs::audio::factory_tags::SFXObj_MomentStrm);
NFS_DIAGNOSTIC_CODE(0x004e0a10, nfs::audio::factory_tags::SFXObj_MomentStrm);
NFS_BIND_CODE(0x004e0ae0, nfs::audio::factory_tags::SFXCTL_3DMomentPos);
NFS_DIAGNOSTIC_CODE(0x004e0ae0, nfs::audio::factory_tags::SFXCTL_3DMomentPos);
NFS_BIND_CODE(0x004e0b20, nfs::audio::factory_tags::SFXCTL_3DFountainPos);
NFS_DIAGNOSTIC_CODE(0x004e0b20, nfs::audio::factory_tags::SFXCTL_3DFountainPos);
NFS_BIND_CODE(0x004e0be0, nfs::audio::factory_tags::SFXObj_WorldObject);
NFS_DIAGNOSTIC_CODE(0x004e0be0, nfs::audio::factory_tags::SFXObj_WorldObject);
NFS_BIND_CODE(0x004e0eb0, nfs::audio::factory_tags::CARSFX_TruckWoosh);
NFS_DIAGNOSTIC_CODE(0x004e0eb0, nfs::audio::factory_tags::CARSFX_TruckWoosh);
NFS_BIND_CODE(0x004e0f70, nfs::audio::factory_tags::SFXCTL_3DTrailerPos);
NFS_DIAGNOSTIC_CODE(0x004e0f70, nfs::audio::factory_tags::SFXCTL_3DTrailerPos);

// EAXAITunerCar
NFS_BIND_CODE(0x004afa00, nfs::audio::factory_tags::ReadVehicleClassName<&nfs::audio::VehicleSoundFactorySet::aiTuner>);
NFS_DIAGNOSTIC_CODE(0x004afa00, nfs::audio::factory_tags::ReadVehicleClassName<&nfs::audio::VehicleSoundFactorySet::aiTuner>);
// EAXCopCar
NFS_BIND_CODE(0x004afa90, nfs::audio::factory_tags::ReadVehicleClassName<&nfs::audio::VehicleSoundFactorySet::police>);
NFS_DIAGNOSTIC_CODE(0x004afa90, nfs::audio::factory_tags::ReadVehicleClassName<&nfs::audio::VehicleSoundFactorySet::police>);
// EAXTruck
NFS_BIND_CODE(0x004afab0, nfs::audio::factory_tags::ReadVehicleClassName<&nfs::audio::VehicleSoundFactorySet::truck>);
NFS_DIAGNOSTIC_CODE(0x004afab0, nfs::audio::factory_tags::ReadVehicleClassName<&nfs::audio::VehicleSoundFactorySet::truck>);
// EAXTrafficCar
NFS_BIND_CODE(0x004afad0, nfs::audio::factory_tags::ReadVehicleClassName<&nfs::audio::VehicleSoundFactorySet::traffic>);
NFS_DIAGNOSTIC_CODE(0x004afad0, nfs::audio::factory_tags::ReadVehicleClassName<&nfs::audio::VehicleSoundFactorySet::traffic>);
// EAXTunerCar
NFS_BIND_CODE(0x004afb80, nfs::audio::factory_tags::ReadVehicleClassName<&nfs::audio::VehicleSoundFactorySet::tuner>);
NFS_DIAGNOSTIC_CODE(0x004afb80, nfs::audio::factory_tags::ReadVehicleClassName<&nfs::audio::VehicleSoundFactorySet::tuner>);
// SFXCTL
NFS_BIND_CODE(0x004b3270, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EE68C>);
NFS_DIAGNOSTIC_CODE(0x004b3270, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EE68C>);
// SFXCTL_Wheel
NFS_BIND_CODE(0x004b3380, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EE69C>);
NFS_DIAGNOSTIC_CODE(0x004b3380, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EE69C>);
// SFXCTL_Shifting
NFS_BIND_CODE(0x004b3550, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EE6CC>);
NFS_DIAGNOSTIC_CODE(0x004b3550, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EE6CC>);
// SFXCTL_AIShifting
NFS_BIND_CODE(0x004b3960, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EE6DC>);
NFS_DIAGNOSTIC_CODE(0x004b3960, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EE6DC>);
// SFXCTL_AccelTrans
NFS_BIND_CODE(0x004b4640, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EE708>);
NFS_DIAGNOSTIC_CODE(0x004b4640, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EE708>);
// SFXCTL_HybridMotor
NFS_BIND_CODE(0x004b4a10, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EE718>);
NFS_DIAGNOSTIC_CODE(0x004b4a10, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EE718>);
// SFXCTL_Physics
NFS_BIND_CODE(0x004b4e30, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EE728>);
NFS_DIAGNOSTIC_CODE(0x004b4e30, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EE728>);
// SFXCTL_AIPhysics
NFS_BIND_CODE(0x004b4f80, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EE738>);
NFS_DIAGNOSTIC_CODE(0x004b4f80, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EE738>);
// SFXCTL_TruckPhysics
NFS_BIND_CODE(0x004b53e0, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EE748>);
NFS_DIAGNOSTIC_CODE(0x004b53e0, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EE748>);
// SFXCTL_Tunnel
NFS_BIND_CODE(0x004b5430, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EE758>);
NFS_DIAGNOSTIC_CODE(0x004b5430, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EE758>);
// SFXCTL_GameState
NFS_BIND_CODE(0x004b5c40, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EE784>);
NFS_DIAGNOSTIC_CODE(0x004b5c40, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EE784>);
// SFXCTL_3DColPos
NFS_BIND_CODE(0x004b5ce0, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EE7A4>);
NFS_DIAGNOSTIC_CODE(0x004b5ce0, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EE7A4>);
// SFXCTL_3DScrapePos
NFS_BIND_CODE(0x004b5d00, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EE7B4>);
NFS_DIAGNOSTIC_CODE(0x004b5d00, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EE7B4>);
// SFXCTL_3DCarPos
NFS_BIND_CODE(0x004b5d20, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EE7C4>);
NFS_DIAGNOSTIC_CODE(0x004b5d20, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EE7C4>);
// SFXCTL_Pathfinder
NFS_BIND_CODE(0x004b6230, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EE7DC>);
NFS_DIAGNOSTIC_CODE(0x004b6230, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EE7DC>);
// SFXCTL_3DHeliPos
NFS_BIND_CODE(0x004b6750, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EEA8C>);
NFS_DIAGNOSTIC_CODE(0x004b6750, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EEA8C>);
// SFXCTL_Helicopter
NFS_BIND_CODE(0x004b6770, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EEA9C>);
NFS_DIAGNOSTIC_CODE(0x004b6770, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EEA9C>);
// EAXCar
NFS_BIND_CODE(0x004d59e0, nfs::audio::factory_tags::EAXCarClassName);
NFS_DIAGNOSTIC_CODE(0x004d59e0, nfs::audio::factory_tags::EAXCarClassName);
// SndBase
NFS_BIND_CODE(0x004d6210, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EF9A8>);
NFS_DIAGNOSTIC_CODE(0x004d6210, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EF9A8>);
// CSTATE_Base
NFS_BIND_CODE(0x004d8eb0, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EF9B8>);
NFS_DIAGNOSTIC_CODE(0x004d8eb0, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EF9B8>);
// CSTATE_Collision
NFS_BIND_CODE(0x004d9340, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EF9C8>);
NFS_DIAGNOSTIC_CODE(0x004d9340, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EF9C8>);
// CSTATE_Main
NFS_BIND_CODE(0x004d93a0, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EF9D8>);
NFS_DIAGNOSTIC_CODE(0x004d93a0, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EF9D8>);
// CSTATE_DriveBy
NFS_BIND_CODE(0x004d93c0, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EF9E8>);
NFS_DIAGNOSTIC_CODE(0x004d93c0, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EF9E8>);
// CSTATE_Music
NFS_BIND_CODE(0x004d9420, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EF9F8>);
NFS_DIAGNOSTIC_CODE(0x004d9420, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EF9F8>);
// CSTATE_Helicopter
NFS_BIND_CODE(0x004d9440, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFA08>);
NFS_DIAGNOSTIC_CODE(0x004d9440, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFA08>);
// SFXCTL_3DRearPos
NFS_BIND_CODE(0x004d9790, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFA18>);
NFS_DIAGNOSTIC_CODE(0x004d9790, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFA18>);
// CSTATE_WorldObject
NFS_BIND_CODE(0x004d9d80, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFA2C>);
NFS_DIAGNOSTIC_CODE(0x004d9d80, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFA2C>);
// SFX_Common
NFS_BIND_CODE(0x004d9ea0, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFA44>);
NFS_DIAGNOSTIC_CODE(0x004d9ea0, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFA44>);
// CARSFX_Shift
NFS_BIND_CODE(0x004d9f50, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFA58>);
NFS_DIAGNOSTIC_CODE(0x004d9f50, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFA58>);
// SFXCTL_3DLeftWindPos
NFS_BIND_CODE(0x004db1b0, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFAA0>);
NFS_DIAGNOSTIC_CODE(0x004db1b0, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFAA0>);
// SFXCTL_3DRightWindPos
NFS_BIND_CODE(0x004db270, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFAB0>);
NFS_DIAGNOSTIC_CODE(0x004db270, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFAB0>);
// SFXCTL_3DRightWheelPos
NFS_BIND_CODE(0x004dbf60, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFAF0>);
NFS_DIAGNOSTIC_CODE(0x004dbf60, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFAF0>);
// SFXCTL_3DLeftWheelPos
NFS_BIND_CODE(0x004dc020, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFB00>);
NFS_DIAGNOSTIC_CODE(0x004dc020, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFB00>);
// CARSFX_TrafficSkids
NFS_BIND_CODE(0x004dc0e0, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFB10>);
NFS_DIAGNOSTIC_CODE(0x004dc0e0, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFB10>);
// CARSFX_DualGinsuEng
NFS_BIND_CODE(0x004dc7a0, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFB50>);
NFS_DIAGNOSTIC_CODE(0x004dc7a0, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFB50>);
// SFXObj_Collision
NFS_BIND_CODE(0x004dd2d0, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFB90>);
NFS_DIAGNOSTIC_CODE(0x004dd2d0, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFB90>);
// SFXObj_Woosh
NFS_BIND_CODE(0x004dd530, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFBA0>);
NFS_DIAGNOSTIC_CODE(0x004dd530, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFBA0>);
// SFXCTL_3DWooshPos
NFS_BIND_CODE(0x004dda20, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFBB0>);
NFS_DIAGNOSTIC_CODE(0x004dda20, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFBB0>);
// SFXObj_Ambience
NFS_BIND_CODE(0x004ddae0, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFBC0>);
NFS_DIAGNOSTIC_CODE(0x004ddae0, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFBC0>);
// SFXObj_Speech
NFS_BIND_CODE(0x004ddb50, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFBD0>);
NFS_DIAGNOSTIC_CODE(0x004ddb50, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFBD0>);
// SFXCTL_3DVoiceActorPos
NFS_BIND_CODE(0x004ddd10, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFBE0>);
NFS_DIAGNOSTIC_CODE(0x004ddd10, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFBE0>);
// SFXObj_Movies
NFS_BIND_CODE(0x004ddd60, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFBF0>);
NFS_DIAGNOSTIC_CODE(0x004ddd60, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFBF0>);
// SFXObj_FEHUD
NFS_BIND_CODE(0x004ddd90, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFC00>);
NFS_DIAGNOSTIC_CODE(0x004ddd90, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFC00>);
// CARSFX_TrafficEngine
NFS_BIND_CODE(0x004dde60, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFC10>);
NFS_DIAGNOSTIC_CODE(0x004dde60, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFC10>);
// SFXCTL_3DTrafficPos
NFS_BIND_CODE(0x004de040, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFC20>);
NFS_DIAGNOSTIC_CODE(0x004de040, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFC20>);
// SFXObj_Reverb
NFS_BIND_CODE(0x004dea00, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFC84>);
NFS_DIAGNOSTIC_CODE(0x004dea00, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFC84>);
// SFXObj_Pathfinder
NFS_BIND_CODE(0x004df040, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFD0C>);
NFS_DIAGNOSTIC_CODE(0x004df040, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFD0C>);
// SFXObj_PFEATrax
NFS_BIND_CODE(0x004df0a0, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFD5C>);
NFS_DIAGNOSTIC_CODE(0x004df0a0, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFD5C>);
// SFXObj_NISStream
NFS_BIND_CODE(0x004dfe20, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFD88>);
NFS_DIAGNOSTIC_CODE(0x004dfe20, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFD88>);
// SFXObj_MomentStrm
NFS_BIND_CODE(0x004e0a20, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFD98>);
NFS_DIAGNOSTIC_CODE(0x004e0a20, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFD98>);
// SFXCTL_3DMomentPos
NFS_BIND_CODE(0x004e0af0, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFDA8>);
NFS_DIAGNOSTIC_CODE(0x004e0af0, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFDA8>);
// SFXCTL_3DFountainPos
NFS_BIND_CODE(0x004e0b30, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFDB8>);
NFS_DIAGNOSTIC_CODE(0x004e0b30, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFDB8>);
// SFXObj_WorldObject
NFS_BIND_CODE(0x004e0bf0, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFDC8>);
NFS_DIAGNOSTIC_CODE(0x004e0bf0, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFDC8>);
// CARSFX_TruckWoosh
NFS_BIND_CODE(0x004e0ec0, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFDE8>);
NFS_DIAGNOSTIC_CODE(0x004e0ec0, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFDE8>);
// SFXCTL_3DTrailerPos
NFS_BIND_CODE(0x004e0f80, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFDF8>);
NFS_DIAGNOSTIC_CODE(0x004e0f80, nfs::audio::factory_tags::ReadClassName<::nfs::copy::data_008EFDF8>);
