#include "game/audio/vehicle/windweather_sound.h"
#include "core/original.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
struct WindWeatherEntry {
    __attribute__((noipa)) static WindWeatherSound* Delete(
        WindWeatherSound* sound, const volatile unsigned& flags) { return sound->Delete(flags); }
};
unsigned WindWeatherSound::TypeInfo() { return NFS_AT(data_008EFACC); }
unsigned WindWeatherSound::TypeName() {
    return *reinterpret_cast<volatile unsigned*>(NFS_AT(data_008EFAD0));
}
unsigned WindWeatherType() { return WindWeatherSound::TypeInfo(); }
unsigned WindWeatherName() { return WindWeatherSound::TypeName(); }
void* NFS_THISCALL StartWindWeather_4dbaf0(void* self) {
    return static_cast<WindWeatherSound*>(self)->Start();
}
void NFS_THISCALL StopWindWeather_4e6880(void* self) {
    static_cast<WindWeatherSound*>(self)->Stop();
}
void NFS_THISCALL UpdateWindWeather_4dbb30(void* self, unsigned /*unread*/) {
    static_cast<WindWeatherSound*>(self)->Update();
}
void NFS_THISCALL PublishWindWeather_4ed930(void* self) {
    static_cast<WindWeatherSound*>(self)->Publish();
}
void NFS_THISCALL PlayWindWeather_4dbb90(void* self) {
    static_cast<WindWeatherSound*>(self)->Play();
}
WindWeatherSound* NFS_THISCALL ConstructWindWeather_4f5980(void* self) {
    return static_cast<WindWeatherSound*>(self)->Construct();
}
void NFS_THISCALL DestroyWindWeather_4f59c0(void* self) {
    static_cast<WindWeatherSound*>(self)->Destroy();
}
WindWeatherSound* NewWindWeather_4f7c60(unsigned end) { return WindWeatherSound::Create(end); }
__attribute__((naked, noipa)) WindWeatherSound* NFS_THISCALL DeleteWindWeather_4f7cd0(void*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[bridge]\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [bridge] "i"(&WindWeatherEntry::Delete) : "memory");
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004dba90, nfs::audio::WindWeatherType);
NFS_DIAGNOSTIC_CODE(0x004dba90, nfs::audio::WindWeatherType);
NFS_BIND_CODE(0x004dbaa0, nfs::audio::WindWeatherName);
NFS_DIAGNOSTIC_CODE(0x004dbaa0, nfs::audio::WindWeatherName);
NFS_BIND_CODE(0x004dbaf0, nfs::audio::StartWindWeather_4dbaf0);
NFS_DIAGNOSTIC_CODE(0x004dbaf0, nfs::audio::StartWindWeather_4dbaf0);
NFS_BIND_CODE(0x004e6880, nfs::audio::StopWindWeather_4e6880);
NFS_DIAGNOSTIC_CODE(0x004e6880, nfs::audio::StopWindWeather_4e6880);
NFS_BIND_CODE(0x004dbb30, nfs::audio::UpdateWindWeather_4dbb30);
NFS_DIAGNOSTIC_CODE(0x004dbb30, nfs::audio::UpdateWindWeather_4dbb30);
NFS_BIND_CODE(0x004ed930, nfs::audio::PublishWindWeather_4ed930);
NFS_DIAGNOSTIC_CODE(0x004ed930, nfs::audio::PublishWindWeather_4ed930);
NFS_BIND_CODE(0x004dbb90, nfs::audio::PlayWindWeather_4dbb90);
NFS_DIAGNOSTIC_CODE(0x004dbb90, nfs::audio::PlayWindWeather_4dbb90);
NFS_BIND_CODE(0x004f5980, nfs::audio::ConstructWindWeather_4f5980);
NFS_DIAGNOSTIC_CODE(0x004f5980, nfs::audio::ConstructWindWeather_4f5980);
NFS_BIND_CODE(0x004f59c0, nfs::audio::DestroyWindWeather_4f59c0);
NFS_DIAGNOSTIC_CODE(0x004f59c0, nfs::audio::DestroyWindWeather_4f59c0);
NFS_BIND_CODE(0x004f7c60, nfs::audio::NewWindWeather_4f7c60);
NFS_DIAGNOSTIC_CODE(0x004f7c60, nfs::audio::NewWindWeather_4f7c60);
NFS_BIND_CODE(0x004f7cd0, nfs::audio::DeleteWindWeather_4f7cd0);
NFS_DIAGNOSTIC_CODE(0x004f7cd0, nfs::audio::DeleteWindWeather_4f7cd0);
