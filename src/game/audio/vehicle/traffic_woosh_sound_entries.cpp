#include "game/audio/vehicle/carsfx_trafficwoosh.h"
#include "core/original.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
struct TrafficWooshEntry {
    __attribute__((noipa)) static TrafficWooshSound* Create(unsigned end) {
        return TrafficWooshSound::Create(end);
    }
    __attribute__((noipa)) static TrafficWooshSound* Delete(
        TrafficWooshSound* sound, const volatile unsigned& flags) { return sound->Delete(flags); }
};
unsigned TrafficWooshSound::TypeInfo() { return NFS_AT(data_008EFC4C); }
unsigned TrafficWooshSound::TypeName() {
    return *reinterpret_cast<volatile unsigned*>(NFS_AT(data_008EFC50));
}
unsigned TrafficWooshType() { return TrafficWooshSound::TypeInfo(); }
unsigned TrafficWooshName() { return TrafficWooshSound::TypeName(); }
void NFS_THISCALL TrafficWooshRelease(void* self) { static_cast<TrafficWooshSound*>(self)->ReleaseWrapper(); }
void NFS_THISCALL TrafficWooshDetach(void* self) { static_cast<TrafficWooshSound*>(self)->ReleaseWrapper(); }
unsigned NFS_THISCALL Value_4de200(void* self) { return static_cast<TrafficWooshSound*>(self)->EffectKind(); }
int NFS_THISCALL HasNearby_4de230(void* self) { return static_cast<TrafficWooshSound*>(self)->HasNearby(); }
long double NFS_THISCALL Distance_4de250(void* self) { return static_cast<TrafficWooshSound*>(self)->RelativeSpeed(); }
void NFS_THISCALL UpdateParams_4e71c0(void* self, int) { static_cast<TrafficWooshSound*>(self)->TryStart(); }
void NFS_THISCALL Update_4f0020(void* self) { static_cast<TrafficWooshSound*>(self)->Update(); }
TrafficWooshSound* NFS_THISCALL Construct_4f6920(void* self) {
    return static_cast<TrafficWooshSound*>(self)->Initialize();
}
void NFS_THISCALL Destroy_4f6960(void* self) { static_cast<TrafficWooshSound*>(self)->Destroy(); }
// Retain the actual first word read before the mutable allocation label.
__attribute__((naked)) TrafficWooshSound* New_4f85e0([[maybe_unused]] unsigned end) {
    asm volatile("movl 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[bridge]\n\t"
        "leal 4(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret" : : [bridge] "i"(&TrafficWooshEntry::Create));
}
// Destruction precedes the BYTE read of the original flags cell; no copyback.
__attribute__((naked)) TrafficWooshSound* NFS_THISCALL Delete_4f8650(
    [[maybe_unused]] void* self, [[maybe_unused]] unsigned flags) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[bridge]\n\tleal 8(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [bridge] "i"(&TrafficWooshEntry::Delete));
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004de1a0, nfs::audio::TrafficWooshType);
NFS_DIAGNOSTIC_CODE(0x004de1a0, nfs::audio::TrafficWooshType);
NFS_BIND_CODE(0x004de1b0, nfs::audio::TrafficWooshName);
NFS_DIAGNOSTIC_CODE(0x004de1b0, nfs::audio::TrafficWooshName);
NFS_BIND_CODE(0x004de1c0, nfs::audio::TrafficWooshRelease);
NFS_DIAGNOSTIC_CODE(0x004de1c0, nfs::audio::TrafficWooshRelease);
NFS_BIND_CODE(0x004de1e0, nfs::audio::TrafficWooshDetach);
NFS_DIAGNOSTIC_CODE(0x004de1e0, nfs::audio::TrafficWooshDetach);
NFS_BIND_CODE(0x004de200, nfs::audio::Value_4de200);
NFS_DIAGNOSTIC_CODE(0x004de200, nfs::audio::Value_4de200);
NFS_BIND_CODE(0x004de230, nfs::audio::HasNearby_4de230);
NFS_DIAGNOSTIC_CODE(0x004de230, nfs::audio::HasNearby_4de230);
NFS_BIND_CODE(0x004de250, nfs::audio::Distance_4de250);
NFS_DIAGNOSTIC_CODE(0x004de250, nfs::audio::Distance_4de250);
NFS_BIND_CODE(0x004e71c0, nfs::audio::UpdateParams_4e71c0);
NFS_DIAGNOSTIC_CODE(0x004e71c0, nfs::audio::UpdateParams_4e71c0);
NFS_BIND_CODE(0x004f0020, nfs::audio::Update_4f0020);
NFS_DIAGNOSTIC_CODE(0x004f0020, nfs::audio::Update_4f0020);
NFS_BIND_CODE(0x004f6920, nfs::audio::Construct_4f6920);
NFS_DIAGNOSTIC_CODE(0x004f6920, nfs::audio::Construct_4f6920);
NFS_BIND_CODE(0x004f6960, nfs::audio::Destroy_4f6960);
NFS_DIAGNOSTIC_CODE(0x004f6960, nfs::audio::Destroy_4f6960);
NFS_BIND_CODE(0x004f85e0, nfs::audio::New_4f85e0);
NFS_DIAGNOSTIC_CODE(0x004f85e0, nfs::audio::New_4f85e0);
NFS_BIND_CODE(0x004f8650, nfs::audio::Delete_4f8650);
NFS_DIAGNOSTIC_CODE(0x004f8650, nfs::audio::Delete_4f8650);
