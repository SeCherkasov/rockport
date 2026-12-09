#include "core/hook.h"
#include "core/original.h"
#include "game/audio/streams/sndstrmwrapper.h"
#include "game/audio/original_data/objects.h"

// The small bodies of the sound engine: the per-car effects, the EAX wrapper
// and the stream wrapper.
//
// Eighteen of them, lifted out of msvc/ where their shape had put them. The
// class name carries CARSFX nine times, EAXSound three, and the rest are the
// connections and the state manager; EA compiled them in zEAXSound.obj and
// zEAXSound2.obj, seven and eleven. The two witnesses were established apart
// and meet here; the addresses, 0x004AEA90..0x004DFC20, are not evidence.
//
// Eleven of the eighteen are empty in the retail build -- an effect that is
// asked to update and has nothing to update.

namespace nfs::audio {
namespace {

// Field access off an object base, by offset. The offsets are read from the
// disassembler; nothing here knows the layout of the objects themselves.
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

}  // namespace

// 0x004AEA90
void NFS_STDCALL EAXSound_SetSndBaseObject(unsigned, unsigned, unsigned, unsigned) {}
// 0x004AF190
void NFS_THISCALL EAXSound_StopSND11(void*) {}
// 0x004AF1A0
void NFS_THISCALL EAXSound_StartSND11(void*) {}
// 0x004B1590
void SoundConn_InitServices() {}
// 0x004B15A0
void SoundConn_RestoreServices() {}

// 0x004D5720
unsigned CARSFX_SingleGinsuEng_GetTypeInfo() { return NFS_AT(data_008EFB3C); }
// 0x004D95A0
void NFS_THISCALL CSTATEMGR_Base_Initialize(void* self, unsigned value) { At<unsigned>(self, 0x0c) = value; }
// 0x004DAA30
unsigned CARSFX_RoadNoise_GetTypeInfo() { return NFS_AT(data_008EFA8C); }
// 0x004DAA40
unsigned CARSFX_RoadNoise_GetTypeName() { return *reinterpret_cast<unsigned*>(NFS_AT_INT(data_008EFA90)); }
// 0x004DC780
unsigned CARSFX_SingleGinsuEng_GetTypeName() { return *reinterpret_cast<unsigned*>(NFS_AT_INT(data_008EFB40)); }


// 0x004DFC20
void NFS_STDCALL SFXObj_PFEATrax_MessagePerpBusted(unsigned) {}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004aea90, nfs::audio::EAXSound_SetSndBaseObject);
NFS_DIAGNOSTIC_CODE(0x004aea90, nfs::audio::EAXSound_SetSndBaseObject);
NFS_BIND_CODE(0x004af190, nfs::audio::EAXSound_StopSND11);
NFS_DIAGNOSTIC_CODE(0x004af190, nfs::audio::EAXSound_StopSND11);
NFS_BIND_CODE(0x004af1a0, nfs::audio::EAXSound_StartSND11);
NFS_DIAGNOSTIC_CODE(0x004af1a0, nfs::audio::EAXSound_StartSND11);
NFS_BIND_CODE(0x004b1590, nfs::audio::SoundConn_InitServices);
NFS_DIAGNOSTIC_CODE(0x004b1590, nfs::audio::SoundConn_InitServices);
NFS_BIND_CODE(0x004b15a0, nfs::audio::SoundConn_RestoreServices);
NFS_DIAGNOSTIC_CODE(0x004b15a0, nfs::audio::SoundConn_RestoreServices);
NFS_BIND_CODE(0x004d5720, nfs::audio::CARSFX_SingleGinsuEng_GetTypeInfo);
NFS_DIAGNOSTIC_CODE(0x004d5720, nfs::audio::CARSFX_SingleGinsuEng_GetTypeInfo);
NFS_BIND_CODE(0x004d95a0, nfs::audio::CSTATEMGR_Base_Initialize);
NFS_DIAGNOSTIC_CODE(0x004d95a0, nfs::audio::CSTATEMGR_Base_Initialize);
NFS_BIND_CODE(0x004daa30, nfs::audio::CARSFX_RoadNoise_GetTypeInfo);
NFS_DIAGNOSTIC_CODE(0x004daa30, nfs::audio::CARSFX_RoadNoise_GetTypeInfo);
NFS_BIND_CODE(0x004daa40, nfs::audio::CARSFX_RoadNoise_GetTypeName);
NFS_DIAGNOSTIC_CODE(0x004daa40, nfs::audio::CARSFX_RoadNoise_GetTypeName);
NFS_BIND_CODE(0x004dc780, nfs::audio::CARSFX_SingleGinsuEng_GetTypeName);
NFS_DIAGNOSTIC_CODE(0x004dc780, nfs::audio::CARSFX_SingleGinsuEng_GetTypeName);
NFS_BIND_CODE(0x004dfc20, nfs::audio::SFXObj_PFEATrax_MessagePerpBusted);
NFS_DIAGNOSTIC_CODE(0x004dfc20, nfs::audio::SFXObj_PFEATrax_MessagePerpBusted);
