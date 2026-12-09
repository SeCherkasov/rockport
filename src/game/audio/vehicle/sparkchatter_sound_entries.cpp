#include "game/audio/vehicle/sparkchatter_sound.h"
#include "core/original.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
namespace {
template<class T> volatile T& Field(void* base, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
}
struct SparkChatterEntry {
    __attribute__((noipa)) static SparkChatterSound* Delete(SparkChatterSound* sound, const volatile unsigned& cell) {
        return sound->Delete(cell);
    }
    __attribute__((noipa)) static void* Match(SparkChatterSound* volatile& cell, void* event, void* record) {
        return SparkChatterSound::Match(cell, event, record);
    }
    __attribute__((noipa)) static void* Unlink(SparkChatterSound* volatile& cell, void* record) {
        return SparkChatterSound::Unlink(cell, record);
    }
};
unsigned SparkChatterSound::TypeInfo() { return NFS_AT(data_008EFA78); }
unsigned SparkChatterSound::TypeName() { return *reinterpret_cast<volatile unsigned*>(NFS_AT(data_008EFA7C)); }
unsigned SparkChatterSound::ControllerKind(unsigned request) {
    if (request == 0) return 2;
    if (request == 1) return 7;
    return 0xffffffffu;
}
void SparkChatterSound::BindRecord(void* item) {
    using Query = void* NFS_THISCALL(void*);
    auto* const table = Field<Query**>(item);
    void* const record = table[1](item);
    const unsigned kind = (Field<unsigned>(record) >> 4) & 0xfff;
    auto* const fields = static_cast<volatile SparkChatterSound*>(this);
    if (kind == 2) fields->record = item;
    else if (kind == 7) fields->extraRecord = item;
}
void SparkChatterSound::AttachSource(void* source) {
    auto* const fields = static_cast<volatile SparkChatterSound*>(this);
    const unsigned kind = Field<unsigned>(source, 0x14);
    fields->source = kind == 2 || kind == 3 || kind == 4 || kind == 12 || kind == 5 ? source : nullptr;
    fields->car = source;
    using Query = unsigned NFS_THISCALL(void*);
    void* const held = fields->source;
    auto* const table = Field<Query**>(held);
    const unsigned answer = table[16](held);
    void* const cursor = static_cast<unsigned char*>(fields->source) + 0xd0;
    fields->kind = answer;
    fields->attributes = cursor;
}
unsigned SparkChatterType() { return SparkChatterSound::TypeInfo(); }
unsigned SparkChatterName() { return SparkChatterSound::TypeName(); }
unsigned NFS_STDCALL SparkChatterKind(unsigned request) { return SparkChatterSound::ControllerKind(request); }
void NFS_THISCALL Keep_4da760(void* self, void* item) { static_cast<SparkChatterSound*>(self)->BindRecord(item); }
void NFS_THISCALL AttachSource_4da7a0(void* self, void* source) { static_cast<SparkChatterSound*>(self)->AttachSource(source); }
void NFS_THISCALL AcquireNode_4da7f0(void* self) { static_cast<SparkChatterSound*>(self)->Acquire(); }
void NFS_THISCALL PublishLimit_4da950(void* self) { static_cast<SparkChatterSound*>(self)->PublishLimit(); }
void NFS_THISCALL Toggle_4da9c0(void* self, [[maybe_unused]] unsigned unused) { static_cast<SparkChatterSound*>(self)->Update(); }
unsigned StoreField_4e6750(const volatile unsigned* source, SparkChatterSound* const volatile* target) {
    return SparkChatterSound::Store(source, target);
}
void NFS_THISCALL Release_4e6760(void* self) { static_cast<SparkChatterSound*>(self)->Release(); }
void NFS_THISCALL PostAttribute_4e8770(void* self) { static_cast<SparkChatterSound*>(self)->Request(); }
void NFS_THISCALL RefreshLevels_4ed340(void* self) { static_cast<SparkChatterSound*>(self)->Publish(); }
SparkChatterSound* NFS_THISCALL Construct_4f56f0(void* self) { return static_cast<SparkChatterSound*>(self)->Construct(); }
void NFS_THISCALL Destroy_4f5750(void* self) { static_cast<SparkChatterSound*>(self)->Destroy(); }
SparkChatterSound* New_4f7b10(unsigned end) { return SparkChatterSound::Create(end); }
// Borrow the physical flags byte; Destroy may change its original caller cell.
__attribute__((naked)) SparkChatterSound* NFS_THISCALL Delete_4f7b60(
    [[maybe_unused]] void* self, [[maybe_unused]] unsigned flags) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[bridge]\n\t"
        "leal 8(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [bridge] "i"(&SparkChatterEntry::Delete) : "memory");
}
// Keep S+4 itself available to the late read after 831ACF, without copyback.
__attribute__((naked)) void* Match_4ed2f0([[maybe_unused]] void* owner,
    [[maybe_unused]] void* event, [[maybe_unused]] void* record) {
    asm volatile("leal 4(%%esp), %%eax\n\tmovl 12(%%esp), %%edx\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\tmovl 12(%%esp), %%edx\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[bridge]\n\tleal 12(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
        : : [bridge] "i"(&SparkChatterEntry::Match) : "memory");
}
__attribute__((naked)) void* Unlink_4da920([[maybe_unused]] void* owner, [[maybe_unused]] void* record) {
    asm volatile("leal 4(%%esp), %%eax\n\tmovl 8(%%esp), %%edx\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[bridge]\n\tleal 8(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        : : [bridge] "i"(&SparkChatterEntry::Unlink) : "memory");
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004da710, nfs::audio::SparkChatterType);
NFS_DIAGNOSTIC_CODE(0x004da710, nfs::audio::SparkChatterType);
NFS_BIND_CODE(0x004da720, nfs::audio::SparkChatterName);
NFS_DIAGNOSTIC_CODE(0x004da720, nfs::audio::SparkChatterName);
NFS_BIND_CODE(0x004da730, nfs::audio::SparkChatterKind);
NFS_DIAGNOSTIC_CODE(0x004da730, nfs::audio::SparkChatterKind);
NFS_BIND_CODE(0x004da760, nfs::audio::Keep_4da760);
NFS_DIAGNOSTIC_CODE(0x004da760, nfs::audio::Keep_4da760);
NFS_BIND_CODE(0x004da7a0, nfs::audio::AttachSource_4da7a0);
NFS_DIAGNOSTIC_CODE(0x004da7a0, nfs::audio::AttachSource_4da7a0);
NFS_BIND_CODE(0x004da7f0, nfs::audio::AcquireNode_4da7f0);
NFS_DIAGNOSTIC_CODE(0x004da7f0, nfs::audio::AcquireNode_4da7f0);
NFS_BIND_CODE(0x004da920, nfs::audio::Unlink_4da920);
NFS_DIAGNOSTIC_CODE(0x004da920, nfs::audio::Unlink_4da920);
NFS_BIND_CODE(0x004da950, nfs::audio::PublishLimit_4da950);
NFS_DIAGNOSTIC_CODE(0x004da950, nfs::audio::PublishLimit_4da950);
NFS_BIND_CODE(0x004da9c0, nfs::audio::Toggle_4da9c0);
NFS_DIAGNOSTIC_CODE(0x004da9c0, nfs::audio::Toggle_4da9c0);
NFS_BIND_CODE(0x004e6750, nfs::audio::StoreField_4e6750);
NFS_DIAGNOSTIC_CODE(0x004e6750, nfs::audio::StoreField_4e6750);
NFS_BIND_CODE(0x004e6760, nfs::audio::Release_4e6760);
NFS_DIAGNOSTIC_CODE(0x004e6760, nfs::audio::Release_4e6760);
NFS_BIND_CODE(0x004e8770, nfs::audio::PostAttribute_4e8770);
NFS_DIAGNOSTIC_CODE(0x004e8770, nfs::audio::PostAttribute_4e8770);
NFS_BIND_CODE(0x004ed2f0, nfs::audio::Match_4ed2f0);
NFS_DIAGNOSTIC_CODE(0x004ed2f0, nfs::audio::Match_4ed2f0);
NFS_BIND_CODE(0x004ed340, nfs::audio::RefreshLevels_4ed340);
NFS_DIAGNOSTIC_CODE(0x004ed340, nfs::audio::RefreshLevels_4ed340);
NFS_BIND_CODE(0x004f56f0, nfs::audio::Construct_4f56f0);
NFS_DIAGNOSTIC_CODE(0x004f56f0, nfs::audio::Construct_4f56f0);
NFS_BIND_CODE(0x004f5750, nfs::audio::Destroy_4f5750);
NFS_DIAGNOSTIC_CODE(0x004f5750, nfs::audio::Destroy_4f5750);
NFS_BIND_CODE(0x004f7b10, nfs::audio::New_4f7b10);
NFS_DIAGNOSTIC_CODE(0x004f7b10, nfs::audio::New_4f7b10);
NFS_BIND_CODE(0x004f7b60, nfs::audio::Delete_4f7b60);
NFS_DIAGNOSTIC_CODE(0x004f7b60, nfs::audio::Delete_4f7b60);
