#include "game/audio/vehicle/carsfx_rain.h"
#include "core/original.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
namespace {
template<class T> volatile T& Field(void* base, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
}
struct RainEntry {
    __attribute__((noipa)) static RainSound* Create(unsigned end) { return RainSound::Create(end); }
    __attribute__((noipa)) static RainSound* Delete(RainSound* sound, const volatile unsigned& flags) {
        return sound->Delete(flags);
    }
    __attribute__((noipa)) static void Update(RainSound* sound, const volatile float& step) {
        sound->Update(step);
    }
};
unsigned RainSound::TypeInfo() { return NFS_AT(data_008EFB7C); }
unsigned RainSound::TypeName() { return *reinterpret_cast<volatile unsigned*>(NFS_AT(data_008EFB80)); }
unsigned RainSound::ControllerKind(unsigned request) { return request != 0 ? 0xffffffffu : 6u; }
void RainSound::BindWeather(void* item) {
    using Query = void* NFS_THISCALL(void*);
    auto* const table = *static_cast<Query***>(item);
    void* const record = table[1](item);
    if ((Field<unsigned>(record) & 0xfff0u) == 0x60u)
        static_cast<volatile RainSound*>(this)->weatherBinding = item;
}
void* RainSound::MarkPacked() {
    void* const packed = static_cast<volatile RainSound*>(this)->packedParameters;
    if (packed != nullptr) Field<unsigned>(packed, 0x3c) = 1;
    return packed;
}
unsigned RainType() { return RainSound::TypeInfo(); }
unsigned RainName() { return RainSound::TypeName(); }
unsigned NFS_STDCALL RainKind(unsigned request) { return RainSound::ControllerKind(request); }
void NFS_THISCALL RainBind(void* self, void* item) { static_cast<RainSound*>(self)->BindWeather(item); }
void* NFS_THISCALL RainMark(void* self) { return static_cast<RainSound*>(self)->MarkPacked(); }
void NFS_THISCALL Play_4dce50(void* self) { static_cast<RainSound*>(self)->Play(); }
void NFS_THISCALL Stop_4dcf30(void* self) { static_cast<RainSound*>(self)->Stop(); }
void NFS_THISCALL Announce_4dcf90(void* self) { static_cast<RainSound*>(self)->Announce(); }
void NFS_THISCALL PublishLimitIfIdle_4dd180(void* self) { static_cast<RainSound*>(self)->PublishLevels(); }
void NFS_THISCALL Release_4e6b10(void* self) { static_cast<RainSound*>(self)->ReleaseVoice(); }
void NFS_THISCALL RearmEffect_4ef270(void* self) { static_cast<RainSound*>(self)->RearmVoice(); }
RainSound* NFS_THISCALL RainConstruct(void* self) { return static_cast<RainSound*>(self)->Initialize(); }
void NFS_THISCALL Destroy_4f6180(void* self) { static_cast<RainSound*>(self)->Destroy(); }
// Preserve the first actual word read before the allocation label is loaded.
__attribute__((naked)) RainSound* New_4f8100([[maybe_unused]] unsigned end) {
    asm volatile("movl 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[bridge]\n\tleal 4(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [bridge] "i"(&RainEntry::Create));
}
// The same physical cell is read after Destroy; there is no copyback.
__attribute__((naked)) RainSound* NFS_THISCALL Delete_4f8150(
    [[maybe_unused]] void* self, [[maybe_unused]] unsigned flags) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[bridge]\n\t"
        "leal 8(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [bridge] "i"(&RainEntry::Delete));
}
// Both late dt loads must see the caller's actual S+4, across callbacks.
__attribute__((naked)) void NFS_THISCALL Update_4dd070(
    [[maybe_unused]] void* self, [[maybe_unused]] float step) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[bridge]\n\t"
        "leal 8(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [bridge] "i"(&RainEntry::Update));
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004dcd90, nfs::audio::RainType);
NFS_DIAGNOSTIC_CODE(0x004dcd90, nfs::audio::RainType);
NFS_BIND_CODE(0x004dcda0, nfs::audio::RainName);
NFS_DIAGNOSTIC_CODE(0x004dcda0, nfs::audio::RainName);
NFS_BIND_CODE(0x004dcdb0, nfs::audio::RainKind);
NFS_DIAGNOSTIC_CODE(0x004dcdb0, nfs::audio::RainKind);
NFS_BIND_CODE(0x004dcdd0, nfs::audio::RainBind);
NFS_DIAGNOSTIC_CODE(0x004dcdd0, nfs::audio::RainBind);
NFS_BIND_CODE(0x004dce40, nfs::audio::RainMark);
NFS_DIAGNOSTIC_CODE(0x004dce40, nfs::audio::RainMark);
NFS_BIND_CODE(0x004dce50, nfs::audio::Play_4dce50);
NFS_DIAGNOSTIC_CODE(0x004dce50, nfs::audio::Play_4dce50);
NFS_BIND_CODE(0x004dcf30, nfs::audio::Stop_4dcf30);
NFS_DIAGNOSTIC_CODE(0x004dcf30, nfs::audio::Stop_4dcf30);
NFS_BIND_CODE(0x004dcf90, nfs::audio::Announce_4dcf90);
NFS_DIAGNOSTIC_CODE(0x004dcf90, nfs::audio::Announce_4dcf90);
NFS_BIND_CODE(0x004dd070, nfs::audio::Update_4dd070);
NFS_DIAGNOSTIC_CODE(0x004dd070, nfs::audio::Update_4dd070);
NFS_BIND_CODE(0x004dd180, nfs::audio::PublishLimitIfIdle_4dd180);
NFS_DIAGNOSTIC_CODE(0x004dd180, nfs::audio::PublishLimitIfIdle_4dd180);
NFS_BIND_CODE(0x004e6b10, nfs::audio::Release_4e6b10);
NFS_DIAGNOSTIC_CODE(0x004e6b10, nfs::audio::Release_4e6b10);
NFS_BIND_CODE(0x004ef270, nfs::audio::RearmEffect_4ef270);
NFS_DIAGNOSTIC_CODE(0x004ef270, nfs::audio::RearmEffect_4ef270);
NFS_BIND_CODE(0x004f6130, nfs::audio::RainConstruct);
NFS_DIAGNOSTIC_CODE(0x004f6130, nfs::audio::RainConstruct);
NFS_BIND_CODE(0x004f6180, nfs::audio::Destroy_4f6180);
NFS_DIAGNOSTIC_CODE(0x004f6180, nfs::audio::Destroy_4f6180);
NFS_BIND_CODE(0x004f8100, nfs::audio::New_4f8100);
NFS_DIAGNOSTIC_CODE(0x004f8100, nfs::audio::New_4f8100);
NFS_BIND_CODE(0x004f8150, nfs::audio::Delete_4f8150);
NFS_DIAGNOSTIC_CODE(0x004f8150, nfs::audio::Delete_4f8150);
