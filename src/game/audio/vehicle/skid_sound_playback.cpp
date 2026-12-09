#include "core/original_data/shared/race_effect_mode_override.h"
#include "game/race/session/session_race_settings.h"
#include "game/audio/banks/message_bank_runtime.h"
#include "game/audio/banks/message_bank_node_lists.h"
#include "game/audio/vehicle/skid_sound.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/effects/sfx_object.h"
#include "core/opaque.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
template<class T> volatile T& Field(void* base, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
template<class Function> Function* Slot(void* object, unsigned offset) {
    return reinterpret_cast<Function*>(Field<unsigned>(Field<void*>(object), offset));
}
struct Creation { SkidSound* sound; SkidRecord* volatile raw = nullptr; volatile int stage = -1; };
void ReleaseCreation(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    const int stage = state.stage;
    state.stage = -1;
    if (stage == 0) CodeAt<void(void*)>(0x004d72d0u)(state.raw);
}
// Native 4DBE73..BEB8 retains Build3 while the remaining parameters are stored.
__attribute__((naked, noipa)) int BuildInitial(SkidRecord*, int) {
    asm volatile("movl 4(%%esp), %%eax\n\tmovl 8(%%esp), %%edx\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tleal 4(%%eax), %%ecx\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $" NFS_ASM_AT(bss_009147DC, +0x0, 0x009147dc) "\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl %%edx, 0x14(%%eax)\n\tmovl $0, 0x18(%%eax)\n\tmovl $0, 0x1c(%%eax)\n\t"
        "movl $0, 0x20(%%eax)\n\tmovl $0, 0x24(%%eax)\n\tmovl $0, 0x28(%%eax)\n\t"
        "movl $0, 0x2c(%%eax)\n\tmovl $0, 0x30(%%eax)\n\tmovl $0, 0x34(%%eax)\n\t"
        "movl $0, 0x38(%%eax)\n\tmovl $0, 0x3c(%%eax)\n\tmovl $0, 0x40(%%eax)\n\t"
        "movl $0, 0x44(%%eax)\n\tmovl $0, 0x48(%%eax)\n\tmovl $0x61a8, 0x4c(%%eax)\n\t"
        "movl $0, 0x50(%%eax)\n\tmovl $0x7fff, 0x54(%%eax)\n\tmovl $0, 0x58(%%eax)\n\t"
        "call " NFS_ASM_CODE(8592010) "\n\taddl $12, %%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
        : : : "memory");
}
}
void SkidSound::Play() {
    Creation state{this};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& state = *static_cast<Creation*>(payload);
        auto* const fields = static_cast<volatile SkidSound*>(state.sound);
        if (Field<void*>(fields->source, 0x34) == nullptr) return;
        void* const packed = fields->levels;
        if (packed != nullptr) Field<unsigned>(packed, 0x3c) = 1;
        const bool forced = static_cast<volatile ::nfs::race::SessionRaceSettings&>(::nfs::race::SessionRaceSettings::Current()).unk_41 != 0
            || *reinterpret_cast<volatile int*>(NFS_AT(raceEffectModeOverride)) != 0;
        SkidRecord* const old = fields->record;
        fields->mode = forced ? 1 : 0;
        if (old != nullptr) ReleaseRecord(old);
        void* const world = *reinterpret_cast<void* volatile*>(NFS_AT(bss_00911FA8));
        CodeAt<void NFS_THISCALL(void*, void*)>(0x004b8db0u)(world, state.sound);
        auto* raw = static_cast<SkidRecord*>(::nfs::audio::MessageBankRuntime::AllocateNodeLocked(0x5c));
        state.raw = raw;
        state.stage = 0;
        if (raw != nullptr) {
            int selectedMode = fields->mode;
            auto* const parameters = static_cast<volatile SkidRecord*>(raw);
            parameters->parameters[0] = 0;
            parameters->parameters[1] = 0;
            parameters->parameters[2] = 0;
            parameters->parameters[3] = 0;
            if (selectedMode < 0) selectedMode = 0;
            else if (selectedMode > 3) selectedMode = 3;
            if (BuildInitial(raw, selectedMode) < 0) {
                void* const device = reinterpret_cast<void*>(NFS_AT(bss_009147DC));
                CodeAt<int NFS_THISCALL(void*, void*)>(0x0083198bu)(device,
                    reinterpret_cast<void*>(NFS_AT(data_008F02F8)));
                CodeAt<int(void*, void*, void*)>(0x00831a8au)(device,
                    reinterpret_cast<unsigned char*>(raw) + 4, raw);
            }
        } else {
            raw = Opaque<SkidRecord*>(nullptr);
        }
        fields->record = raw;
        void* const inner = Field<void*>(raw);
        state.stage = -1;
        unsigned reading = 0;
        if (inner != nullptr)
            MessageBankNodeLists::ReadReferenceCount(inner, &reading);
        fields->enabled = 1;
    }, ReleaseCreation, &state);
}
void SkidSound::AttachWheel(void* supplied, unsigned offset, unsigned wheel,
    volatile unsigned& controllerCell, AttachmentTail& tail) {
    void* const owner = static_cast<volatile SkidSound*>(this)->controller;
    Field<void*>(this, offset) = supplied;
    // Hold the table across Wheel, but read its setter slot after the callback.
    void* const setterTable = Field<void*>(supplied);
    const unsigned position = CodeAt<unsigned NFS_THISCALL(void*, unsigned, unsigned)>(
        0x004b3420u)(owner, wheel, 2);
    using Set = void NFS_THISCALL(void*, unsigned);
    void* const setterReceiver = Field<void*>(this, offset);
    Set* const setter = reinterpret_cast<Set*>(Field<unsigned>(setterTable, 0x38));
    setter(setterReceiver, position);
    void* const receiver = Field<void*>(this, offset);
    void* const tailTable = Field<void*>(receiver);
    controllerCell = 0;
    tail.receiver = receiver;
    tail.target = Field<unsigned>(tailTable, 0x40);
}
void SkidSound::Attach(volatile unsigned& controllerCell, AttachmentTail& tail) {
    tail.receiver = nullptr;
    tail.target = 0;
    void* const supplied = reinterpret_cast<void*>(controllerCell);
    using Kind = const unsigned* NFS_THISCALL(void*);
    const unsigned* const record = Slot<Kind>(supplied, 4)(supplied);
    const unsigned kind = (Field<unsigned>(const_cast<unsigned*>(record)) >> 4) & 0xfffu;
    if (kind == 1) static_cast<volatile SkidSound*>(this)->controller = supplied;
    else if (kind == 0xb) AttachWheel(supplied, 0x40, 1, controllerCell, tail);
    else if (kind == 0xc) AttachWheel(supplied, 0x3c, 0, controllerCell, tail);
}
void* NFS_THISCALL SkidSound::PostSurfaceAttribute(SkidSound* sound) {
    int index = static_cast<volatile SkidSound*>(sound)->selectionIndex;
    if (index <= 0) index = 0;
    else if (index > 1) index = 1;
    void* const world = *reinterpret_cast<void* volatile*>(NFS_AT(bss_00911FA8));
    void* const collection = Field<void*>(world, 0x94);
    void* values = CodeAt<void* NFS_THISCALL(void*, unsigned, int)>(0x00454810u)(
        collection, 0xbd6f7135u, index);
    if (values == nullptr) values = CodeAt<void*(unsigned)>(0x006269b0u)(16);
    const unsigned first = Field<unsigned>(values);
    const unsigned second = Field<unsigned>(values, 4);
    const unsigned third = Field<unsigned>(values, 8);
    const unsigned fourth = Field<unsigned>(values, 12);
    return SFXObj::PostAsset(sound, first, second, third, fourth, 8, 4, ~0u, 1);
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004e8810, nfs::audio::SkidSound::PostSurfaceAttribute);
NFS_DIAGNOSTIC_CODE(0x004e8810, nfs::audio::SkidSound::PostSurfaceAttribute);
