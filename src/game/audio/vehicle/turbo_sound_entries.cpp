#include "game/audio/vehicle/carsfx_turbo.h"
#include "core/original.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
namespace {
template<class T> volatile T& Field(void* p, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(p) + offset);
}
}
struct TurboEntry {
    __attribute__((noipa)) static TurboSound* Create(volatile unsigned& cell) { return TurboSound::Create(cell); }
    __attribute__((noipa)) static TurboSound* Delete(TurboSound* sound, const volatile unsigned& cell) { return sound->Delete(cell); }
    __attribute__((noipa)) static void Update(TurboSound* sound, const volatile float& cell) { sound->Update(cell); }
    __attribute__((noipa)) static int Spool(TurboSound* sound, const volatile float& cell) { return sound->UpdateSpool(cell); }
    __attribute__((noipa)) static int Blowoff(TurboSound* sound, volatile unsigned& cell) { return sound->PlayBlowoff(cell); }
    __attribute__((noipa)) static int Start(TurboSound* sound, volatile unsigned* cells) { return sound->StartLoop(cells); }
};
unsigned TurboSound::TypeInfo() { return NFS_AT(data_008EFA68); }
unsigned TurboSound::TypeName() { return *reinterpret_cast<volatile unsigned*>(NFS_AT(data_008EFA6C)); }
unsigned TurboSound::ControllerKind(unsigned request) {
    if (request == 0) return 2;
    if (request == 1) return 7;
    if (request == 2) return 4;
    return 0xffffffffu;
}
void TurboSound::BindRecord(void* item) {
    using Query = void* NFS_THISCALL(void*);
    auto* const table = Field<Query**>(item);
    void* const record = table[1](item);
    const unsigned kind = (Field<unsigned>(record) >> 4) & 0xfff;
    auto* const fields = static_cast<volatile TurboSound*>(this);
    if (kind == 2) fields->blowoffRecord = item;
    else if (kind == 4) fields->engine = item;
    else if (kind == 7) fields->extraRecord = item;
}
void TurboSound::AttachSource(void* source) {
    auto* const fields = static_cast<volatile TurboSound*>(this);
    const unsigned kind = Field<unsigned>(source, 0x14);
    fields->source = kind == 2 || kind == 3 || kind == 4 || kind == 12 || kind == 5 ? source : nullptr;
    const unsigned cursor = reinterpret_cast<unsigned>(fields->source) + 0xf8u;
    fields->car = source;
    fields->attributes = reinterpret_cast<void*>(cursor);
    fields->state = 0;
}
void TurboSound::Detach() {
    using Release = void NFS_THISCALL(void*);
    auto* const table = Field<Release**>(this);
    table[8](this);
    static_cast<volatile TurboSound*>(this)->enabled = 0;
}
unsigned TurboType() { return TurboSound::TypeInfo(); }
unsigned TurboName() { return TurboSound::TypeName(); }
unsigned NFS_STDCALL TurboKind(unsigned request) { return TurboSound::ControllerKind(request); }
void NFS_THISCALL TurboBind(void* self, void* item) { static_cast<TurboSound*>(self)->BindRecord(item); }
void NFS_THISCALL TurboAttach(void* self, void* source) { static_cast<TurboSound*>(self)->AttachSource(source); }
void NFS_THISCALL TurboDetach(void* self) { static_cast<TurboSound*>(self)->Detach(); }
void NFS_THISCALL Request_4e87d0(void* self) { static_cast<TurboSound*>(self)->Request(); }
void NFS_THISCALL ResetAndRebind_4f3580(void* self) { static_cast<TurboSound*>(self)->Initialize(); }
void NFS_THISCALL Release2_4e6640(void* self) { static_cast<TurboSound*>(self)->ReleaseVoices(); }
void NFS_THISCALL DriveEffect_4e66b0(void* self, unsigned step) { static_cast<TurboSound*>(self)->Drive(step); }
unsigned NFS_THISCALL IsDone_4da470(void* self) { return static_cast<TurboSound*>(self)->IsDone(); }
void NFS_THISCALL PushEngineLevels_4ed040(void* self) { static_cast<TurboSound*>(self)->PublishLevels(); }
TurboSound* NFS_THISCALL Construct_4f55b0(void* self) { return static_cast<TurboSound*>(self)->Construct(); }
void NFS_THISCALL Destroy_4f5660(void* self) { static_cast<TurboSound*>(self)->Destroy(); }
// Actual incoming label cell is overwritten before allocation and re-read by EH.
__attribute__((naked)) TurboSound* New_4f7a60([[maybe_unused]] unsigned end) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[bridge]\n\tleal 4(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [bridge] "i"(&TurboEntry::Create));
}
__attribute__((naked)) TurboSound* NFS_THISCALL Delete_4f7af0([[maybe_unused]] void* self, [[maybe_unused]] unsigned flags) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[bridge]\n\t"
        "leal 8(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [bridge] "i"(&TurboEntry::Delete));
}
__attribute__((naked)) void NFS_THISCALL Update_4ecf40([[maybe_unused]] void* self, [[maybe_unused]] unsigned step) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[bridge]\n\t"
        "leal 8(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [bridge] "i"(&TurboEntry::Update));
}
__attribute__((naked)) int NFS_THISCALL CARSFX_Turbo_UpdateSpool([[maybe_unused]] void* self, [[maybe_unused]] float step) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[bridge]\n\t"
        "leal 8(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [bridge] "i"(&TurboEntry::Spool));
}
__attribute__((naked)) int NFS_THISCALL CARSFX_Turbo_PlayBlowoff([[maybe_unused]] void* self,
    [[maybe_unused]] int a, [[maybe_unused]] int b, [[maybe_unused]] int c, [[maybe_unused]] int d, [[maybe_unused]] int owner) {
    asm volatile("leal 20(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[bridge]\n\t"
        "leal 8(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $20"
        : : [bridge] "i"(&TurboEntry::Blowoff));
}
__attribute__((naked)) int NFS_THISCALL Start_4ed210([[maybe_unused]] void* self,
    [[maybe_unused]] unsigned a, [[maybe_unused]] int scale, [[maybe_unused]] unsigned c,
    [[maybe_unused]] unsigned d, [[maybe_unused]] unsigned e) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[bridge]\n\t"
        "leal 8(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $20"
        : : [bridge] "i"(&TurboEntry::Start));
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004da1c0, nfs::audio::TurboType);
NFS_DIAGNOSTIC_CODE(0x004da1c0, nfs::audio::TurboType);

NFS_BIND_CODE(0x004da1d0, nfs::audio::TurboName);
NFS_DIAGNOSTIC_CODE(0x004da1d0, nfs::audio::TurboName);

NFS_BIND_CODE(0x004da1e0, nfs::audio::TurboKind);
NFS_DIAGNOSTIC_CODE(0x004da1e0, nfs::audio::TurboKind);

NFS_BIND_CODE(0x004da210, nfs::audio::TurboBind);
NFS_DIAGNOSTIC_CODE(0x004da210, nfs::audio::TurboBind);

NFS_BIND_CODE(0x004da260, nfs::audio::TurboAttach);
NFS_DIAGNOSTIC_CODE(0x004da260, nfs::audio::TurboAttach);

NFS_BIND_CODE(0x004da2b0, nfs::audio::TurboDetach);
NFS_DIAGNOSTIC_CODE(0x004da2b0, nfs::audio::TurboDetach);

NFS_BIND_CODE(0x004da2f0, nfs::audio::CARSFX_Turbo_PlayBlowoff);
NFS_DIAGNOSTIC_CODE(0x004da2f0, nfs::audio::CARSFX_Turbo_PlayBlowoff);

NFS_BIND_CODE(0x004da470, nfs::audio::IsDone_4da470);
NFS_DIAGNOSTIC_CODE(0x004da470, nfs::audio::IsDone_4da470);

NFS_BIND_CODE(0x004da510, nfs::audio::CARSFX_Turbo_UpdateSpool);
NFS_DIAGNOSTIC_CODE(0x004da510, nfs::audio::CARSFX_Turbo_UpdateSpool);

NFS_BIND_CODE(0x004e6640, nfs::audio::Release2_4e6640);
NFS_DIAGNOSTIC_CODE(0x004e6640, nfs::audio::Release2_4e6640);

NFS_BIND_CODE(0x004e66b0, nfs::audio::DriveEffect_4e66b0);
NFS_DIAGNOSTIC_CODE(0x004e66b0, nfs::audio::DriveEffect_4e66b0);

NFS_BIND_CODE(0x004e87d0, nfs::audio::Request_4e87d0);
NFS_DIAGNOSTIC_CODE(0x004e87d0, nfs::audio::Request_4e87d0);

NFS_BIND_CODE(0x004ecf40, nfs::audio::Update_4ecf40);
NFS_DIAGNOSTIC_CODE(0x004ecf40, nfs::audio::Update_4ecf40);

NFS_BIND_CODE(0x004ed040, nfs::audio::PushEngineLevels_4ed040);
NFS_DIAGNOSTIC_CODE(0x004ed040, nfs::audio::PushEngineLevels_4ed040);

NFS_BIND_CODE(0x004ed210, nfs::audio::Start_4ed210);
NFS_DIAGNOSTIC_CODE(0x004ed210, nfs::audio::Start_4ed210);

NFS_BIND_CODE(0x004f3580, nfs::audio::ResetAndRebind_4f3580);
NFS_DIAGNOSTIC_CODE(0x004f3580, nfs::audio::ResetAndRebind_4f3580);

NFS_BIND_CODE(0x004f55b0, nfs::audio::Construct_4f55b0);
NFS_DIAGNOSTIC_CODE(0x004f55b0, nfs::audio::Construct_4f55b0);

NFS_BIND_CODE(0x004f5660, nfs::audio::Destroy_4f5660);
NFS_DIAGNOSTIC_CODE(0x004f5660, nfs::audio::Destroy_4f5660);

NFS_BIND_CODE(0x004f7a60, nfs::audio::New_4f7a60);
NFS_DIAGNOSTIC_CODE(0x004f7a60, nfs::audio::New_4f7a60);

NFS_BIND_CODE(0x004f7af0, nfs::audio::Delete_4f7af0);
NFS_DIAGNOSTIC_CODE(0x004f7af0, nfs::audio::Delete_4f7af0);
