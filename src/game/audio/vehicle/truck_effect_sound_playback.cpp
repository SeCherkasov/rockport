#if !defined(__x86_64__)
#include "game/audio/banks/message_bank_runtime.h"
#include "game/audio/vehicle/truck_effect_sound.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
template<class T> volatile T& Field(void* object, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
struct Creation {
    TruckEffectSound* sound;
    unsigned seed;
    int credit;
    TruckEffectRecord* volatile raw = nullptr;
    volatile int stage = -1;
};
void ReleaseCreation(void* payload) {
    auto& context = *static_cast<Creation*>(payload);
    const int stage = context.stage;
    context.stage = -1;
    // Independent native states 0 and 1 both release the saved raw local.
    if (stage == 0 || stage == 1) CodeAt<void(void*)>(0x004d5580u)(context.raw);
}
// 4F12A9..12C7 / 4F1464..1482: outgoing Build3 precedes remaining stores.
__attribute__((naked, noipa)) int BuildInitial(TruckEffectRecord*, int) {
    asm volatile(
        "movl 4(%%esp), %%eax\n\tmovl 8(%%esp), %%edx\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tleal 4(%%eax), %%ecx\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $" NFS_ASM_AT(bss_00914844, +0x0, 0x00914844) "\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl %%edx, 0x10(%%eax)\n\tmovl $0x61a8, 0x14(%%eax)\n\t"
        "movl $0, 0x18(%%eax)\n\tmovl $0x7fff, 0x1c(%%eax)\n\tmovl $0, 0x20(%%eax)\n\t"
        "call " NFS_ASM_CODE(8592010) "\n\taddl $12, %%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
        : : : "memory");
}
int SignedBits(unsigned bits) {
    int value;
    __builtin_memcpy(&value, &bits, sizeof(value));
    return value;
}
}
int TruckEffectSound::Clamp(int value, int low, int high) {
    if (value < low) return low;
    return value > high ? high : value;
}
int TruckEffectSound::GatedLowHalf(void* levels) {
    if (levels == nullptr) return 0;
    void* const world = *reinterpret_cast<void* volatile*>(NFS_AT(bss_00911FA8));
    void* const state = Field<void*>(world, 0x24);
    const unsigned open = Field<unsigned>(state, 0x24);
    // Native reads the packed word even when the world gate is closed.
    const unsigned word = Field<unsigned>(levels);
    return open != 0 ? static_cast<int>(word & 0xffffu) : 0;
}
TruckEffectRecord* TruckEffectSound::BuildRecord(unsigned seed, int stage) {
    Creation context{this, seed, stage};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& context = *static_cast<Creation*>(payload);
        auto* const fields = static_cast<volatile TruckEffectSound*>(context.sound);
        auto* const raw = static_cast<TruckEffectRecord*>(
            ::nfs::audio::MessageBankRuntime::AllocateNodeLocked(0x24));
        context.raw = raw;
        context.stage = context.credit;  // Arm after allocation, including null.
        if (raw != nullptr) {
            const int pitch = GatedLowHalf(fields->levels);
            auto* const words = static_cast<volatile TruckEffectRecord*>(raw);
            words->seed = Clamp(SignedBits(context.seed), 0, 15);
            words->volume = 0;
            words->offset = 0;
            if (BuildInitial(raw, Clamp(pitch, 0, 0xffff)) < 0) {
                void* const device = reinterpret_cast<void*>(NFS_AT(bss_00914844));
                CodeAt<int NFS_THISCALL(void*, void*)>(0x0083198bu)(
                    device, reinterpret_cast<void*>(NFS_AT(data_008F02B0)));
                CodeAt<int(void*, void*, void*)>(0x00831a8au)(
                    device, reinterpret_cast<unsigned char*>(raw) + 4, raw);
            }
        }
        context.stage = -1;  // Disarm before the owner publishes record28.
    }, ReleaseCreation, &context);
    return context.raw;
}
}  // namespace nfs::audio

#endif
