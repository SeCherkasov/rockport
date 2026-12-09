#if defined(__x86_64__)
#include "game/audio/vehicle/sparkchatter_sound.h"
namespace nfs::audio { void SparkChatterSound::Acquire() { AcquireSparkChatterVoice(*this); } }
#else
#include "game/audio/banks/message_bank_runtime.h"
#include "game/audio/banks/message_bank_node_lists.h"
#include "game/audio/vehicle/sparkchatter_sound.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
template<class T> volatile T& Field(void* base, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
struct Creation {
    SparkChatterSound* sound;
    volatile unsigned scratch = 0;
    volatile int stage = -1;
};
void ReleaseCreation(void* payload) {
    auto& context = *static_cast<Creation*>(payload);
    const int stage = context.stage;
    context.stage = -1;
    if (stage == 0)
        CodeAt<void(void*)>(0x004d3dc0u)(reinterpret_cast<void*>(context.scratch));
    else if (stage == 1)
        Global<unsigned>(NFS_AT(bss_00914AB8)) = Global<unsigned>(NFS_AT(bss_00914AB8)) & ~1u;
}
// 4DA864: Build's three words precede all node parameter stores.
__attribute__((naked, noinline)) int InitializeNode(SparkChatterSound*, void*, int) {
    asm volatile("pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3, -8\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6, -12\n\t"
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5, -16\n\t"
        "movl 16(%%esp), %%ebx\n\tmovl 20(%%esp), %%esi\n\tmovl 24(%%esp), %%eax\n\t"
        "leal 4(%%esi), %%ebp\n\tpushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $" NFS_ASM_AT(bss_0091485C, +0x0, 0x0091485c) "\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl %%eax, (%%ebp)\n\tmovl %%ebx, 8(%%esi)\n\t"
        "movl $0, 0xc(%%esi)\n\tmovl $0, 0x10(%%esi)\n\tmovl $0, 0x14(%%esi)\n\t"
        "movl $0, 0x18(%%esi)\n\tmovl $0, 0x1c(%%esi)\n\tmovl $0, 0x20(%%esi)\n\t"
        "movl $0, 0x24(%%esi)\n\tmovl $0, 0x28(%%esi)\n\tmovl $0, 0x2c(%%esi)\n\t"
        "call " NFS_ASM_CODE(8592010) "\n\taddl $12, %%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "popl %%ebp\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 5\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        "popl %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 3\n\tret"
        : : : "memory");
}
// 4ED30F reads the borrowed owner while Set's two cdecl words remain pending.
__attribute__((naked, noinline)) SparkChatterSound* SetAndBorrowOwner(SparkChatterSound* volatile&, void*) {
    asm volatile("pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3, -8\n\t"
        "movl 8(%%esp), %%ebx\n\tmovl 12(%%esp), %%eax\n\taddl $4, %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $" NFS_ASM_AT(bss_0091487C, +0x0, 0x0091487c) "\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call " NFS_ASM_CODE(8592079) "\n\tmovl (%%ebx), %%eax\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "popl %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 3\n\tret"
        : : : "memory");
}
// 4ED319: subscription argument is pending before its callback address is stored.
__attribute__((naked, noinline)) void RegisterMatch(SparkChatterSound*, void*) {
    asm volatile("movl 4(%%esp), %%ecx\n\tmovl 8(%%esp), %%edx\n\t"
        "leal 0x14(%%edx), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl $" NFS_ASM_CODE(5138256) ", 0x1c(%%edx)\n\t"
        "call " NFS_ASM_CODE(8591424) "\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : : "memory");
}
}
void SparkChatterSound::Acquire() {
    Creation context{this};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& context = *static_cast<Creation*>(payload);
        auto* const sound = context.sound;
        auto* const fields = static_cast<volatile SparkChatterSound*>(sound);
        void* const packed = fields->packedParameters;
        if (packed != nullptr) Field<unsigned>(packed, 0x3c) = 1;
        CodeAt<void NFS_THISCALL(void*, void*)>(0x004b8db0u)(
            Global<void*>(NFS_AT(bss_00911FA8)), sound);
        void* const node = ::nfs::audio::MessageBankRuntime::AllocateNodeLocked(0x30);
        context.scratch = reinterpret_cast<unsigned>(node);
        context.stage = 0;
        if (node != nullptr) {
            int volume = Field<int>(Field<void*>(fields->source, 0xd8), 0x94);
            if (volume < 0) volume = 0;
            else if (volume > 100) volume = 100;
            if (InitializeNode(sound, node, volume) < 0) {
                void* const list = reinterpret_cast<void*>(NFS_AT(bss_0091485C));
                CodeAt<void* NFS_THISCALL(void*, void*)>(0x0083198bu)(
                    list, reinterpret_cast<void*>(NFS_AT(data_008F0268)));
                CodeAt<int(void*, void*, void*)>(0x00831a8au)(
                    list, static_cast<unsigned char*>(node) + 4, node);
            }
        }
        const unsigned char flags = Global<unsigned char>(NFS_AT(bss_00914AB8));
        context.stage = -1;
        fields->node = node;
        if ((flags & 1) == 0) {
            Global<unsigned>(NFS_AT(bss_00914AB8)) = Global<unsigned>(NFS_AT(bss_00914AB8)) | 1u;
            void* const listener = Field<void*>(node);
            context.stage = 1;
            context.scratch = 0;
            if (listener != nullptr)
                MessageBankNodeLists::ReadReferenceCount(listener, &context.scratch);
            Global<unsigned>(NFS_AT(bss_00914AB4)) = context.scratch;
        }
        context.stage = -1;
    }, ReleaseCreation, &context);
}
void SparkChatterSound::ReleaseNode(void* held) {
    auto* const fields = static_cast<volatile SparkChatterSound*>(this);
    if (held != nullptr) {
        void* const listener = Field<void*>(held);
        if (listener != nullptr) CodeAt<void* NFS_THISCALL(void*)>(0x00831782u)(listener);
        CodeAt<void(void*)>(0x00831682u)(held);
        fields->node = nullptr;
    }
    fields->record = nullptr;
    fields->unk_30 = 0;
}
void SparkChatterSound::Release() {
    ReleaseNode(static_cast<volatile SparkChatterSound*>(this)->node);
}
void* SparkChatterSound::Match(SparkChatterSound* volatile& ownerCell, void* event, void* record) {
    const unsigned key = Field<unsigned>(event, 8);
    if (key != Field<unsigned>(record)) return event;
    SparkChatterSound* const owner = SetAndBorrowOwner(ownerCell, record);
    RegisterMatch(owner, record);
    return reinterpret_cast<void*>(static_cast<unsigned>(MessageBankNodeLists::Register0cLocked(
        owner, static_cast<unsigned char*>(record) + 0x24)));
}
void* SparkChatterSound::Unlink(SparkChatterSound* volatile& ownerCell, void* record) {
    void* const object = Field<void*>(record);
    using Release = void NFS_THISCALL(void*);
    auto* const table = Field<Release**>(object);
    table[12](object);
    SparkChatterSound* const owner = ownerCell;
    MessageBankNodeLists::Remove08Locked(owner, static_cast<unsigned char*>(record) + 0x14);
    return reinterpret_cast<void*>(static_cast<unsigned>(MessageBankNodeLists::Remove0cLocked(
        owner, static_cast<unsigned char*>(record) + 0x24)));
}
unsigned SparkChatterSound::Store(const volatile unsigned* source, SparkChatterSound* const volatile* targetCell) {
    SparkChatterSound* const target = *targetCell;
    const unsigned value = *source;
    static_cast<volatile SparkChatterSound*>(target)->selected = reinterpret_cast<const void*>(value);
    return value;
}
}  // namespace nfs::audio

#endif
