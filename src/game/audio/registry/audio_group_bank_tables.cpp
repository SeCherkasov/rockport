#include "game/audio/registry/audio_group_registry.h"
#include "game/audio/registry/audio_group_registry_slots.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
constexpr unsigned EntryCount = 24;
constexpr unsigned BankWordCount = 0x441;
using BankWord = unsigned __attribute__((may_alias));

void* volatile* ResidentGroups() {
    auto* groups = static_cast<void* volatile*>(ResidentBankSlots());
    __asm__("" : "+r"(groups));
    return groups;
}

void CopyBankContents(volatile BankWord* destination, const volatile BankWord* source) {
    for (unsigned word = 0; word < BankWordCount; ++word) {
        const unsigned value = source[word];
        destination[word] = value;
    }
}

void ExchangeBankContents(AudioGroup* first, AudioGroup* second,
                          void* volatile* secondSlot, BankWord* saved) {
    // Exchange the 0x1104-byte allocations, leaving resident pointer slots fixed.
    CopyBankContents(saved, reinterpret_cast<const volatile BankWord*>(first));
    CopyBankContents(reinterpret_cast<volatile BankWord*>(first),
                     reinterpret_cast<const volatile BankWord*>(second));
    // The preceding copy can affect the publicly stored destination pointer.
    AudioGroup* const destination = static_cast<AudioGroup*>(*secondSlot);
    CopyBankContents(reinterpret_cast<volatile BankWord*>(destination), saved);
}
} // namespace

unsigned AudioGroupRegistry::ActivateBankIncoming(const volatile unsigned* input) {
    const unsigned indexWord = input[0];
    const int index = __builtin_bit_cast(int, indexWord);
    if (index < 0 || index >= static_cast<int>(ResidentBankCount)) return 0;
    const volatile AudioGroup* const group = static_cast<AudioGroup*>(ResidentGroups()[index]);
    if (group == nullptr || group->header == nullptr) return 0;

    // Native borrows the key only after the index, group and header checks.
    const unsigned key = input[1];
    const unsigned requestedVariation = key & 0xf0000000u;
    if (requestedVariation != 0 && (group->selector & requestedVariation) == 0) return 0;
    if ((group->selector & key & 0x0f000000u) == 0) return 0;
    *reinterpret_cast<AudioGroup* volatile*>(::nfs::audio::ActiveBankAddress()) =
        const_cast<AudioGroup*>(group);
    // Publication precedes a fresh selector reply, including possible aliases.
    return group->selector;
}

__attribute__((naked, noipa))
unsigned AudioGroupRegistry::ActivateBank(int, unsigned) {
    __asm__ volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\t"
        "addl $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : [body] "i" (&AudioGroupRegistry::ActivateBankIncoming) : "memory");
}

int AudioGroupRegistry::CountEntries(unsigned mask) {
    int total = 0;
    for (unsigned index = 0; index < ResidentBankCount; ++index) {
        if ((mask & (0x01000000u << index)) == 0) continue;
        const volatile AudioGroup* const group = static_cast<AudioGroup*>(ResidentGroups()[index]);
        if (group == nullptr) continue;
        for (unsigned slot = 0; slot < EntryCount; ++slot) {
            if (group->entries[slot] != nullptr) ++total;
        }
    }
    return total;
}

void AudioGroupRegistry::SortBanks() {
    // This is the algorithm's content buffer, not a native stack-frame mirror.
    BankWord saved[BankWordCount];
    void* volatile* const groups = ResidentGroups();
    for (unsigned index = 0; index < ResidentBankCount; ++index) {
        if (groups[index] == nullptr) continue;
        for (unsigned later = index + 1; later < ResidentBankCount; ++later) {
            AudioGroup* const second = static_cast<AudioGroup*>(groups[later]);
            if (second == nullptr) continue;
            AudioGroup* const first = static_cast<AudioGroup*>(groups[index]);
            const unsigned firstSelector = static_cast<volatile AudioGroup*>(first)->selector;
            const unsigned secondSelector = static_cast<volatile AudioGroup*>(second)->selector;
            if (firstSelector > secondSelector) {
                ExchangeBankContents(first, second, groups + later, saved);
            }
        }
    }
}
} // namespace nfs::audio

NFS_BIND_CODE(0x0082e390, nfs::audio::AudioGroupRegistry::ActivateBank);
NFS_DIAGNOSTIC_CODE(0x0082e390, nfs::audio::AudioGroupRegistry::ActivateBank);
NFS_BIND_CODE(0x0082cca0, nfs::audio::AudioGroupRegistry::CountEntries);
NFS_DIAGNOSTIC_CODE(0x0082cca0, nfs::audio::AudioGroupRegistry::CountEntries);
NFS_BIND_CODE(0x0082e470, nfs::audio::AudioGroupRegistry::SortBanks);
NFS_DIAGNOSTIC_CODE(0x0082e470, nfs::audio::AudioGroupRegistry::SortBanks);
