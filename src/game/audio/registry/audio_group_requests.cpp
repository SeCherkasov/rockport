#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/registry/audio_group_registry_slots.h"
#include "game/audio/registry/audio_group_registry.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "game/audio/commands/sound_track_commands.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
using OwnerCommand = void NFS_THISCALL(void*, unsigned, unsigned);
}

// 0x00829AC0: resolve the live command under the registry gate, then borrow
// the trailing public words for its driver's virtual operation.
int AudioGroupRegistry::DispatchOwnerCommandIncoming(const volatile unsigned* input) {
    if (Acquire() == 0) return -18;
    int reply = -8;
    auto* const record = static_cast<SoundTrackRecord*>(FindCommand(input[0]));
    if (record != nullptr && (record->flags & 0x08000000u) == 0) {
        void* const owner = record->driver;
        if (owner != nullptr) {
            auto* const table = *static_cast<OwnerCommand***>(owner);
            const unsigned second = input[2];
            const unsigned first = input[1];
            reply = 0;
            table[0x64 / sizeof(void*)](owner, first, second);
        }
    }
    Release();
    return reply;
}

// 0x00829F60: native refusal after acquiring the gate intentionally returns
// without releasing it. This preserves the source contract, including that
// asymmetry; this refactoring does not add exceptional cleanup.
int AudioGroupRegistry::MeasureSpanRateIncoming(const volatile unsigned* input) {
    if (Acquire() == 0) return -18;
    const unsigned mask = input[0];
    if (SelectForRequest(mask | 0x0f000000u) == 0) return 0;

    unsigned bit = 0;
    while (bit < 24 && (mask & (1u << bit)) == 0) ++bit;
    void* const group = Global<void*>(::nfs::audio::ActiveBankAddress());
    if (bit > At<unsigned char>(At<void*>(group, 0x18), 0x0d)) return 0;

    const int unit = LargestSpanRate(static_cast<int>(bit));
    const int count = __builtin_bit_cast(int, input[1]);
    int reply;
    auto* const truncate = ::nfs::math::LoadX87TruncationEntry();
    // _ftol consumes ST(0) and returns EDX:EAX. Keep the original integer
    // loads, extended multiply and double addition before that boundary.
    __asm__ volatile(
        "fildl %[unit]\n\tfimull %[count]\n\tfaddl %[half]\n\tcall *%[truncate]"
        : "=a"(reply)
        : [unit] "m"(unit), [count] "m"(count),
          [half] "m"(NFS_OBJ(sharedDoubleHalf)), [truncate] "r"(truncate)
        : "edx", "ecx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    Release();
    return reply;
}

__attribute__((naked, noipa))
int AudioGroupRegistry::DispatchOwnerCommand(unsigned, unsigned, unsigned) {
    __asm__ volatile(
        "leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&AudioGroupRegistry::DispatchOwnerCommandIncoming) : "memory");
}

__attribute__((naked, noipa))
int AudioGroupRegistry::MeasureSpanRate(unsigned, int) {
    __asm__ volatile(
        "leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&AudioGroupRegistry::MeasureSpanRateIncoming) : "memory");
}
} // namespace nfs::audio

NFS_BIND_CODE(0x00829ac0, nfs::audio::AudioGroupRegistry::DispatchOwnerCommand);
NFS_DIAGNOSTIC_CODE(0x00829ac0, nfs::audio::AudioGroupRegistry::DispatchOwnerCommand);
NFS_BIND_CODE(0x00829f60, nfs::audio::AudioGroupRegistry::MeasureSpanRate);
NFS_DIAGNOSTIC_CODE(0x00829f60, nfs::audio::AudioGroupRegistry::MeasureSpanRate);
