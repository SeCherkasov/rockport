#include "game/audio/state/audio_clock_state.h"
#include "game/audio/registry/audio_group_registry.h"
#include "game/audio/registry/audio_group_registry_slots.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
void Service_82e510();

namespace {
template<class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
} // namespace

void AudioGroupRegistry::ServiceLoadedBanks() {
    void** const slots = ResidentBankSlots();
    for (unsigned index = 0; index < ResidentBankCount; ++index) {
        auto* const group = static_cast<AudioGroup*>(slots[index]);
        if (group == nullptr || group->header == nullptr) {
            continue;
        }
        const unsigned kinds = group->selector;
        if ((kinds & 0xf0000000u) == 0 || (kinds & 0x0f000000u) == 0) {
            continue;
        }
        Global<void*>(::nfs::audio::ActiveBankAddress()) = group;
        // Publication can alias this field: the native tests it again here.
        if (group->selector != 0) {
            SelectMostUrgentEntry();
            Service_82e510();
        }
    }
}

int AudioGroupRegistry::TickActive(const volatile unsigned* incoming) {
    if (Acquire() == 0) {
        return 0;
    }
    // Native reads the caller's byte only after Acquire has returned.
    const unsigned char mode =
        *reinterpret_cast<const volatile unsigned char*>(incoming);
    void* const loader = NFS_OBJ(bss_009C29A8);
    NFS_OBJ(data_0090D1E1, .field_00) = mode;
    unsigned now = 0;
    if (loader != nullptr) {
        using ClockFn = unsigned NFS_THISCALL(void*);
        auto* const clock = reinterpret_cast<ClockFn**>(*static_cast<void**>(loader));
        now = clock[4](loader);
    }
    ::nfs::audio::AudioGroupTimestamp() = now;
    SetPlaybackPaused(0);
    ServiceLoadedBanks();
    SetPlaybackPaused(1);
    return Release();
}

// 0x0082E710. This small ABI boundary preserves incoming EAX's upper24 on
// the suspended branch. The active path borrows the original mode word;
// TickActive realigns its native4 entry for ordinary C++ calls.
__attribute__((naked, noipa)) int AudioGroupRegistry::Tick(unsigned char) {
    asm volatile(
        "movb %[suspended],%%al\n\t"
        "testb %%al,%%al\n\tjnz 1f\n\t"
        "leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[active]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "1: ret"
        : : [suspended] "m"(*reinterpret_cast<const volatile unsigned char*>(
                                ::nfs::audio::kAudioGroupRegistrySuspended.Address())),
            [active] "i"(&TickActive)
        : "memory");
}

// 0x0082B9B0 used 0x0082E7D0 to tick with mode 0x20; neither timer
// argument is read. Keep the native tick's raw EAX path at this boundary.
void AudioGroupRegistry::ServiceTimer(unsigned, int) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "andl $-16,%%esp\n\tsubl $12,%%esp\n\t"
        "movl $%c[tick],%%eax\n\tpushl $0x20\n\tcall *%%eax\n\t"
        "leave\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [tick] "i"(&Tick)
        : "eax", "ecx", "edx", "cc", "memory");
}
} // namespace nfs::audio

NFS_BIND_CODE(0x0082e710, nfs::audio::AudioGroupRegistry::Tick);
NFS_DIAGNOSTIC_CODE(0x0082e710, nfs::audio::AudioGroupRegistry::Tick);
NFS_BIND_CODE(0x0082b9b0, nfs::audio::AudioGroupRegistry::ServiceTimer);
NFS_DIAGNOSTIC_CODE(0x0082b9b0, nfs::audio::AudioGroupRegistry::ServiceTimer);
