#if defined(__x86_64__)
#include "game/audio/vehicle/windnoise_sound.h"
namespace nfs::audio { void* WindNoiseSound::Publish() { return PublishWindSound(*this); } }
#else
#include "game/audio/banks/message_bank_runtime.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/audio/banks/message_bank_node_lists.h"
#include "game/audio/vehicle/windnoise_sound.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
template<class T> volatile T& Field(void* base, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
struct Creation { WindNoiseSound* sound; void* raw = nullptr; volatile int stage = -1; };
void ReleaseCreation(void* payload) {
    auto& context = *static_cast<Creation*>(payload);
    const int stage = context.stage;
    context.stage = -1;
    if (stage == 0) CodeAt<void(void*)>(0x004d4ca0u)(context.raw);
}
// Preserve native ECX world and the single callee-cleaned outgoing word.
__attribute__((naked, noinline)) void SetName(WindNoiseSound*) {
    asm volatile("movl " NFS_ASM_AT(bss_00911FA8, +0x0, 0x00911fa8) ", %%ecx\n\tpushl 4(%%esp)\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall " NFS_ASM_CODE(4951472) "\n\t"
        ".cfi_adjust_cfa_offset -4\n\tret" : : : "memory");
}
// 4DB4A2..4DB4E8: pending Build3 precedes all fourteen settings stores.
__attribute__((naked, noinline)) int BuildInitial(void*) {
    asm volatile("movl 4(%%esp), %%eax\n\tleal 4(%%eax), %%edx\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $" NFS_ASM_AT(bss_009147FC, +0x0, 0x009147fc) "\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl $0x1000, 4(%%eax)\n\tmovl $0, 8(%%eax)\n\tmovl $0, 12(%%eax)\n\t"
        "movl $0, 16(%%eax)\n\tmovl $0, 20(%%eax)\n\tmovl $0, 24(%%eax)\n\t"
        "movl $0, 28(%%eax)\n\tmovl $0, 32(%%eax)\n\tmovl $0, 36(%%eax)\n\t"
        "movl $0x61a8, 40(%%eax)\n\tmovl $0, 44(%%eax)\n\tmovl $0x7fff, 48(%%eax)\n\t"
        "movl $0, 52(%%eax)\n\tmovl $15, 56(%%eax)\n\t"
        "call " NFS_ASM_CODE(8592010) "\n\taddl $12, %%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
        : : : "memory");
}
// 4DB526: coordinate word is pending before raw-allocation credit is disarmed.
__attribute__((naked, noinline)) void HandOffFirst(WindNoiseSound*, void*, volatile int*) {
    asm volatile("movl 4(%%esp), %%edx\n\tmovl 8(%%esp), %%ecx\n\t"
        "movl 12(%%esp), %%eax\n\taddl $0x90, %%edx\n\t"
        "movl (%%ecx), %%ecx\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\tmovl $-1, (%%eax)\n\t"
        "movl 12(%%esp), %%eax\n\tmovl 0x38(%%ecx), %%edx\n\tmovl %%eax, %%ecx\n\t"
        "call *%%edx\n\t.cfi_adjust_cfa_offset -4\n\tret" : : : "memory");
}
int Clamp(int value, int maximum) { return value < 0 ? 0 : value > maximum ? maximum : value; }
int Scale(unsigned level, int master) {
    const unsigned product = level * static_cast<unsigned>(master);
    return static_cast<int>(product) >> 15;
}
}
void WindNoiseSound::Start() {
    if (*reinterpret_cast<volatile unsigned*>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0) return;
    auto* const fields = static_cast<volatile WindNoiseSound*>(this);
    void* const linked = fields->levels;
    if (linked != nullptr) Field<unsigned>(linked, 0x3c) = 1;
    fields->requested = 1;
    fields->stamp = CodeAt<unsigned()>(0x0045ce40u)();
    fields->flag29 = 0;
    SetName(this);
    Creation context{this};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& context = *static_cast<Creation*>(payload);
        auto* const fields = static_cast<volatile WindNoiseSound*>(context.sound);
        void* const raw = ::nfs::audio::MessageBankRuntime::AllocateNodeLocked(0x3c);
        context.raw = raw;
        context.stage = 0;  // Includes null, exactly as the native raw credit.
        if (raw != nullptr && BuildInitial(raw) < 0) {
            CodeAt<void NFS_THISCALL(void*, unsigned)>(0x0083198bu)(
                reinterpret_cast<void*>(NFS_AT(bss_009147FC)), NFS_AT(data_008F0298));
            CodeAt<int(unsigned, void*, void*)>(0x00831a8au)(NFS_AT(bss_009147FC),
                static_cast<unsigned char*>(raw) + 4, raw);
        }
        void* const first = fields->firstPlayer;
        fields->driver = raw;
        HandOffFirst(context.sound, first, &context.stage);
        using Begin = void NFS_THISCALL(void*, unsigned);
        void* const firstAgain = fields->firstPlayer;
        Field<Begin**>(firstAgain)[15](firstAgain, 0);
        using Position = void NFS_THISCALL(void*, void*);
        void* const second = fields->secondPlayer;
        Field<Position**>(second)[14](second, context.sound->secondPosition);
        void* const secondAgain = fields->secondPlayer;
        Field<Begin**>(secondAgain)[15](secondAgain, 0);
        fields->enabled = 1;
    }, ReleaseCreation, &context);
}
void* WindNoiseSound::Publish() {
    auto* const fields = static_cast<volatile WindNoiseSound*>(this);
    void* const levels = fields->levels;
    const unsigned left = levels != nullptr ? Field<unsigned>(levels, 4) & 0x7fff : 0;
    const int master = fields->master;
    const int side = Scale(left, master);
    const unsigned up = levels != nullptr ? (Field<unsigned>(levels, 4) >> 16) & 0x7fff : 0;
    const int height = Scale(up, master);
    const unsigned ahead = levels != nullptr ? Field<unsigned>(levels, 8) & 0x7fff : 0;
    const int depth = Scale(ahead, master);
    void* const block = fields->driver;
    void* const inner = Field<void*>(block);
    unsigned handle = 0;
    if (inner != nullptr)
        MessageBankNodeLists::ReadReferenceCount(inner, &handle);
    void* target = fields->driver;
    Field<int>(target, 8) = Clamp(side, 0x7fff);
    target = fields->driver;
    Field<int>(target, 0xc) = Clamp(height, 0x7fff);
    target = fields->driver;
    Field<int>(target, 0x24) = Clamp(depth, 0x7fff);
    void* sourceLevels = fields->levels;
    int angle = 0;
    if (sourceLevels != nullptr)
        angle = CodeAt<int(unsigned)>(0x004ea620u)((Field<unsigned>(sourceLevels, 8) >> 16) & 0xffff);
    target = fields->driver;
    Field<int>(target, 4) = Clamp(angle, 0x4000);
    sourceLevels = fields->levels;
    int value = 0;
    if (sourceLevels != nullptr) {
        void* const world = *reinterpret_cast<void* volatile*>(NFS_AT(bss_00911FA8));
        void* const record = Field<void*>(world, 0x24);
        void* const gate = Field<void*>(record, 0x24);
        const unsigned word = Field<unsigned>(sourceLevels);
        if (gate != nullptr) value = word & 0xffff;
    }
    target = fields->driver;
    Field<int>(target, 0x10) = Clamp(value, 0xffff);
    sourceLevels = fields->levels;
    value = 0;
    if (sourceLevels != nullptr) {
        void* const world = *reinterpret_cast<void* volatile*>(NFS_AT(bss_00911FA8));
        void* const record = Field<void*>(world, 0x24);
        void* const gate = Field<void*>(record, 0x24);
        const unsigned word = Field<unsigned>(sourceLevels);
        if (gate != nullptr) value = word >> 16;
    }
    target = fields->driver;
    Field<int>(target, 0x14) = Clamp(value, 0xffff);
    const int distance = fields->distance;
    target = fields->driver;
    Field<int>(target, 0x18) = Clamp(distance, 0x410);
    void* const result = fields->driver;
    Field<unsigned>(result, 0x30) = 0x7fff;
    auto* const tail = static_cast<unsigned char*>(fields->driver);
    void* const tailInner = Field<void*>(tail);
    if (tailInner != nullptr)
        return CodeAt<void* NFS_THISCALL(void*, void*)>(0x0083179cu)(tailInner, tail + 4);
    return result;  // Native no-inner EAX is the earlier +30 receiver.
}
}  // namespace nfs::audio

#endif
