#include "game/audio/vehicle/carsfx_traffichorn.h"
#include "core/original.h"
#include "core/hook.h"

namespace nfs::audio {
struct TrafficHornEntry {
    __attribute__((noipa)) static TrafficHornSound* Traffic(volatile unsigned& cell) {
        return TrafficHornSound::Create(cell, false);
    }
    __attribute__((noipa)) static TrafficHornSound* Truck(volatile unsigned& cell) {
        return TrafficHornSound::Create(cell, true);
    }
    __attribute__((noipa)) static TrafficHornSound* Delete(
        TrafficHornSound* owner, const volatile unsigned& cell) { return owner->Delete(cell); }
    __attribute__((noipa)) static void Begin(
        TrafficHornSound* owner, const volatile unsigned& cell) { owner->BeginHonk(cell); }
    __attribute__((noipa)) static void Update(
        TrafficHornSound* owner, const volatile unsigned& cell) { owner->UpdateState(cell); }
};
unsigned TrafficHornType() { return TrafficHornSound::TypeInfo(false); }
unsigned TrafficHornName() { return TrafficHornSound::TypeName(false); }
unsigned TruckHornType() { return TrafficHornSound::TypeInfo(true); }
unsigned TruckHornName() { return TrafficHornSound::TypeName(true); }
unsigned NFS_STDCALL TrafficHornController(unsigned item) { return TrafficHornSound::ControllerMask(item); }
unsigned NFS_STDCALL TruckHornController(unsigned) { return TrafficHornSound::TruckController(); }
void NFS_THISCALL TrafficHornAttach(void* self, void* item) { static_cast<TrafficHornSound*>(self)->AttachController(item); }
void NFS_THISCALL EndCarHonk_4de0e0(void* self) { static_cast<TrafficHornSound*>(self)->EndHonk(); }
void NFS_THISCALL TrafficHornLimit(void* self) { static_cast<TrafficHornSound*>(self)->PublishLimit(); }
void NFS_THISCALL Release_4e6e20(void* self) { static_cast<TrafficHornSound*>(self)->ReleaseVoice(); }
unsigned NFS_THISCALL TrafficHornHasVoice(void* self) { return static_cast<TrafficHornSound*>(self)->HasVoice() ? 1u : 0u; }
void NFS_THISCALL TrafficHornFade(void* self) { static_cast<TrafficHornSound*>(self)->FadeIfForced(); }
unsigned char NFS_THISCALL IsNoticed_4e7000(void* self, int index) { return static_cast<TrafficHornSound*>(self)->Notices(index); }
void NFS_THISCALL TrafficHornEmpty(void* self) { static_cast<TrafficHornSound*>(self)->EmptyUpdate(); }
void NFS_THISCALL TrafficHornParameters(void* self) { static_cast<TrafficHornSound*>(self)->UpdateParameters(); }
TrafficHornSound* NFS_THISCALL Construct_4f67e0(void* self) { return static_cast<TrafficHornSound*>(self)->Initialize(); }
void NFS_THISCALL Destroy_4f68b0(void* self) { static_cast<TrafficHornSound*>(self)->Destroy(); }
__attribute__((naked)) TrafficHornSound* New_4f8500([[maybe_unused]] unsigned end) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t"
        "call %P[bridge]\n\tleal 4(%%esp), %%esp\n\tret"
        : : [bridge] "i"(&TrafficHornEntry::Traffic));
}
__attribute__((naked)) TrafficHornSound* New_4f9bd0([[maybe_unused]] unsigned end) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t"
        "call %P[bridge]\n\tleal 4(%%esp), %%esp\n\tret"
        : : [bridge] "i"(&TrafficHornEntry::Truck));
}
__attribute__((naked)) TrafficHornSound* NFS_THISCALL Delete_4f85c0([[maybe_unused]] void* self, [[maybe_unused]] unsigned flags) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %P[bridge]\n\tleal 8(%%esp), %%esp\n\tret $4"
        : : [bridge] "i"(&TrafficHornEntry::Delete));
}
__attribute__((naked)) TrafficHornSound* NFS_THISCALL Delete_4f9c70([[maybe_unused]] void* self, [[maybe_unused]] unsigned flags) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %P[bridge]\n\tleal 8(%%esp), %%esp\n\tret $4"
        : : [bridge] "i"(&TrafficHornEntry::Delete));
}
__attribute__((naked)) void NFS_THISCALL BeginHonk_4e6ed0([[maybe_unused]] void* self, [[maybe_unused]] int level) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %P[bridge]\n\tleal 8(%%esp), %%esp\n\tret $4"
        : : [bridge] "i"(&TrafficHornEntry::Begin));
}
__attribute__((naked)) void NFS_THISCALL CARSFX_TrafficHorn_UpdateParams([[maybe_unused]] void* self, [[maybe_unused]] float step) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %P[bridge]\n\tleal 8(%%esp), %%esp\n\tret $4"
        : : [bridge] "i"(&TrafficHornEntry::Update));
}
__attribute__((naked)) void NFS_THISCALL TrafficHornParameterRelay([[maybe_unused]] void* self) {
    asm volatile("jmp %P[target]" : : [target] "i"(&TrafficHornParameters));
}
__attribute__((naked)) void NFS_THISCALL TruckHornDestructorRelay([[maybe_unused]] void* self) {
    asm volatile("jmp %P[target]" : : [target] "i"(&Destroy_4f68b0));
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004de070, nfs::audio::TrafficHornType);
NFS_DIAGNOSTIC_CODE(0x004de070, nfs::audio::TrafficHornType);
NFS_BIND_CODE(0x004de080, nfs::audio::TrafficHornName);
NFS_DIAGNOSTIC_CODE(0x004de080, nfs::audio::TrafficHornName);
NFS_BIND_CODE(0x004de090, nfs::audio::TruckHornType);
NFS_DIAGNOSTIC_CODE(0x004de090, nfs::audio::TruckHornType);
NFS_BIND_CODE(0x004de0a0, nfs::audio::TruckHornName);
NFS_DIAGNOSTIC_CODE(0x004de0a0, nfs::audio::TruckHornName);
NFS_BIND_CODE(0x004de0b0, nfs::audio::TrafficHornController);
NFS_DIAGNOSTIC_CODE(0x004de0b0, nfs::audio::TrafficHornController);
NFS_BIND_CODE(0x004de0c0, nfs::audio::TrafficHornAttach);
NFS_DIAGNOSTIC_CODE(0x004de0c0, nfs::audio::TrafficHornAttach);
NFS_BIND_CODE(0x004de0e0, nfs::audio::EndCarHonk_4de0e0);
NFS_DIAGNOSTIC_CODE(0x004de0e0, nfs::audio::EndCarHonk_4de0e0);
NFS_BIND_CODE(0x004de100, nfs::audio::TrafficHornLimit);
NFS_DIAGNOSTIC_CODE(0x004de100, nfs::audio::TrafficHornLimit);
NFS_BIND_CODE(0x004de150, nfs::audio::Release_4e6e20);
NFS_DIAGNOSTIC_CODE(0x004de150, nfs::audio::Release_4e6e20);
NFS_BIND_CODE(0x004de190, nfs::audio::TrafficHornHasVoice);
NFS_DIAGNOSTIC_CODE(0x004de190, nfs::audio::TrafficHornHasVoice);
NFS_BIND_CODE(0x004e6e20, nfs::audio::Release_4e6e20);
NFS_DIAGNOSTIC_CODE(0x004e6e20, nfs::audio::Release_4e6e20);
NFS_BIND_CODE(0x004e6e60, nfs::audio::Release_4e6e20);
NFS_DIAGNOSTIC_CODE(0x004e6e60, nfs::audio::Release_4e6e20);
NFS_BIND_CODE(0x004e6ea0, nfs::audio::TrafficHornFade);
NFS_DIAGNOSTIC_CODE(0x004e6ea0, nfs::audio::TrafficHornFade);
NFS_BIND_CODE(0x004e6ed0, nfs::audio::BeginHonk_4e6ed0);
NFS_DIAGNOSTIC_CODE(0x004e6ed0, nfs::audio::BeginHonk_4e6ed0);
NFS_BIND_CODE(0x004e7000, nfs::audio::IsNoticed_4e7000);
NFS_DIAGNOSTIC_CODE(0x004e7000, nfs::audio::IsNoticed_4e7000);
NFS_BIND_CODE(0x004efdb0, nfs::audio::CARSFX_TrafficHorn_UpdateParams);
NFS_DIAGNOSTIC_CODE(0x004efdb0, nfs::audio::CARSFX_TrafficHorn_UpdateParams);
NFS_BIND_CODE(0x004eff30, nfs::audio::TrafficHornEmpty);
NFS_DIAGNOSTIC_CODE(0x004eff30, nfs::audio::TrafficHornEmpty);
NFS_BIND_CODE(0x004eff40, nfs::audio::TrafficHornParameters);
NFS_DIAGNOSTIC_CODE(0x004eff40, nfs::audio::TrafficHornParameters);
NFS_BIND_CODE(0x004f3fc0, nfs::audio::TrafficHornParameterRelay);
NFS_DIAGNOSTIC_CODE(0x004f3fc0, nfs::audio::TrafficHornParameterRelay);
NFS_BIND_CODE(0x004f67e0, nfs::audio::Construct_4f67e0);
NFS_DIAGNOSTIC_CODE(0x004f67e0, nfs::audio::Construct_4f67e0);
NFS_BIND_CODE(0x004f68b0, nfs::audio::Destroy_4f68b0);
NFS_DIAGNOSTIC_CODE(0x004f68b0, nfs::audio::Destroy_4f68b0);
NFS_BIND_CODE(0x004f8500, nfs::audio::New_4f8500);
NFS_DIAGNOSTIC_CODE(0x004f8500, nfs::audio::New_4f8500);
NFS_BIND_CODE(0x004f85b0, nfs::audio::TruckHornController);
NFS_DIAGNOSTIC_CODE(0x004f85b0, nfs::audio::TruckHornController);
NFS_BIND_CODE(0x004f85c0, nfs::audio::Delete_4f85c0);
NFS_DIAGNOSTIC_CODE(0x004f85c0, nfs::audio::Delete_4f85c0);
NFS_BIND_CODE(0x004f9bd0, nfs::audio::New_4f9bd0);
NFS_DIAGNOSTIC_CODE(0x004f9bd0, nfs::audio::New_4f9bd0);
NFS_BIND_CODE(0x004f9c70, nfs::audio::Delete_4f9c70);
NFS_DIAGNOSTIC_CODE(0x004f9c70, nfs::audio::Delete_4f9c70);
NFS_BIND_CODE(0x004f9c90, nfs::audio::TruckHornDestructorRelay);
NFS_DIAGNOSTIC_CODE(0x004f9c90, nfs::audio::TruckHornDestructorRelay);
