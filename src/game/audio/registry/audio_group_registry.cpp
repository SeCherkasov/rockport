#include "game/audio/registry/audio_group_registry.h"
#include "game/audio/registry/audio_group_registry_slots.h"
#include "game/thread/semaphore.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"


namespace nfs::audio {
constinit detail::AudioBankRegistryState detail::audioBankRegistryState{};
namespace {
using Word = unsigned __attribute__((may_alias));
using Byte = unsigned char __attribute__((may_alias));
using Half = unsigned short __attribute__((may_alias));
template<class T> volatile T& At(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template<class T> volatile T& Field(void* object, unsigned offset) {
    return At<T>(reinterpret_cast<unsigned>(object) + offset);
}
unsigned FirstSlot() { return reinterpret_cast<unsigned>(ResidentBankSlots()); }
unsigned SlotEnd() { return FirstSlot() + sizeof(ResidentBankSlots()); }
unsigned ActiveSlot() { return ::nfs::audio::ActiveBankAddress(); }
AudioGroup* GroupAt(unsigned slot) { return static_cast<AudioGroup*>(At<void*>(slot)); }
int Signed(unsigned bits) { return __builtin_bit_cast(int, bits); }

// Native copies at most sixteen bytes and deliberately does not append NUL.
void FoldName(unsigned key, unsigned source) {
    for (unsigned index = 0; index < 16; ++index) {
        const unsigned char value = At<Byte>(source + index);
        At<Byte>(key + index) = value;
        if (value == 0) break;
        At<Byte>(key + index) = value | 0x20u;
    }
}
bool SameName(unsigned key, unsigned record) {
    for (;;) {
        const unsigned char first = At<Byte>(key);
        if (first != At<Byte>(record)) return false;
        if (first == 0) return true;
        const unsigned char second = At<Byte>(key + 1);
        if (second != At<Byte>(record + 1)) return false;
        key += 2;
        record += 2;
        if (second == 0) return true;
    }
}
} // namespace

int AudioGroupRegistry::Acquire() {
    if (At<Byte>(::nfs::audio::kAudioGroupRegistryOpen.Address()) == 0) return 0;
    auto* const semaphore = At<thread::Semaphore*>(::nfs::audio::kAudioGroupRegistrySemaphore.Address());
    volatile unsigned deadline = 0;
    return thread::Semaphore::WaitUntil(semaphore, &deadline) == 0 ? 1 : 0;
}
int AudioGroupRegistry::Release() {
    auto* const semaphore = At<thread::Semaphore*>(::nfs::audio::kAudioGroupRegistrySemaphore.Address());
    At<Word>(ActiveSlot()) = 0;
    return thread::Semaphore::Release(semaphore, 1);
}

__attribute__((noipa)) void AudioGroupRegistry::InstallCallbacksIncoming(volatile unsigned* input) {
    const unsigned first = input[0];
    const unsigned second = input[1];
    const unsigned third = input[2];
    At<Word>(NFS_AT(bss_009C2968)) = first;
    At<Word>(NFS_AT(bss_009C296C)) = second;
    At<Word>(NFS_AT(bss_009C2970)) = third;
}

__attribute__((noipa)) int AudioGroupRegistry::SetEntryByteIncoming(volatile unsigned* input) {
    if (Acquire() == 0) return -18;
    int result = -8;
    if (input[1] <= 0x7fu) {
        unsigned mask = input[0];
        for (unsigned group = 0; group < ResidentBankCount; ++group) {
            if (ActivateBank(static_cast<int>(group), mask) == 0) continue;
            for (unsigned bit = 0, offset = 0x40; offset < 0xa0; ++bit, offset += 4) {
                void* const current = At<void*>(ActiveSlot());
                void* const entry = Field<void*>(current, offset);
                if (entry == nullptr) continue;
                // The held mask for the next Activate changes only on this path.
                mask = input[0];
                if ((mask & (1u << bit)) != 0) {
                    const unsigned char value = At<Byte>(reinterpret_cast<unsigned>(input) + 4);
                    Field<Byte>(entry, 1) = value;
                    result = 0;
                }
            }
        }
    }
    Release();
    return result;
}

__attribute__((noipa)) int AudioGroupRegistry::SetNamedValueIncoming(
    volatile unsigned* input, void* scratch) {
    const unsigned source = input[1];
    if (source == 0) return -8;
    const unsigned key = reinterpret_cast<unsigned>(scratch);
    // Key[16], result, and loop index occupy the original 24-byte scratch.
    At<Word>(key + 16) = static_cast<unsigned>(-8);
    FoldName(key, source);
    input[0] = input[0] & 0x0f000000u;
    for (void* volatile& slot : ResidentBankSlots()) {
        auto* const group = static_cast<AudioGroup*>(slot);
        if (group == nullptr) continue;
        auto* const header = Field<AudioGroupHeader*>(group, 0x18);
        if (header == nullptr) continue;
        const unsigned selector = input[0];
        if ((Field<Word>(group, 0x14) & selector) == 0) continue;
        const unsigned char initialCount = Field<Byte>(header, 0x11);
        At<Word>(key + 20) = 0;
        if (initialCount == 0) continue;
        input[1] = 0;
        do {
            auto* const current = static_cast<AudioGroup*>(slot);
            const unsigned records = Field<Word>(current, 0x2c);
            const unsigned offset = input[1];
            const unsigned record = records + offset;
            if (At<Byte>(record) != 0 && SameName(key, record)) {
                const unsigned value = input[2];
                At<Word>(record + 16) = value;
                At<Word>(key + 16) = 0;
            }
            const unsigned oldOffset = input[1];
            const unsigned index = At<Word>(key + 20);
            input[1] = oldOffset + 0x14u;
            auto* const fresh = static_cast<AudioGroup*>(slot);
            auto* const freshHeader = Field<AudioGroupHeader*>(fresh, 0x18);
            const unsigned count = Field<Byte>(freshHeader, 0x11);
            const unsigned next = index + 1;
            At<Word>(key + 20) = next;
            if (Signed(next) >= static_cast<int>(count)) break;
        } while (true);
    }
    return Signed(At<Word>(key + 16));
}

__attribute__((noipa)) int AudioGroupRegistry::GetNamedValueIncoming(
    volatile unsigned* input, void* scratch) {
    const unsigned source = input[1];
    if (source == 0 || input[2] == 0) return -8;
    const unsigned key = reinterpret_cast<unsigned>(scratch);
    // Key[16], held record base, count, result are the native 28-byte scratch.
    At<Word>(key + 24) = static_cast<unsigned>(-8);
    FoldName(key, source);
    input[0] = input[0] & 0x0f000000u;
    unsigned slot = FirstSlot();
    input[1] = slot;
    do {
        AudioGroup* const group = GroupAt(slot);
        if (group != nullptr) {
            auto* const header = Field<AudioGroupHeader*>(group, 0x18);
            if (header != nullptr) {
                const unsigned selector = input[0];
                if ((Field<Word>(group, 0x14) & selector) != 0) {
                    const unsigned count = Field<Byte>(header, 0x11);
                    At<Word>(key + 20) = count;
                    if (Signed(count) > 0) {
                        const unsigned records = Field<Word>(group, 0x2c);
                        At<Word>(key + 16) = records;
                        unsigned index = 0;
                        unsigned record = records;
                        for (;;) {
                            if (At<Byte>(record) == 0) break;
                            if (SameName(key, record)) {
                                const unsigned base = At<Word>(key + 16);
                                const unsigned value = At<Word>(base + index * 0x14u + 16);
                                const unsigned output = input[2];
                                At<Word>(output) = value;
                                At<Word>(key + 24) = 0;
                                break;
                            }
                            const unsigned freshCount = At<Word>(key + 20);
                            ++index;
                            record += 0x14u;
                            if (Signed(index) >= Signed(freshCount)) break;
                        }
                    }
                }
            }
        }
        slot = input[1] + 4;
        input[1] = slot;
    } while (Signed(slot) < Signed(SlotEnd()));
    return Signed(At<Word>(key + 24));
}

__attribute__((noipa)) int AudioGroupRegistry::SetControlIncoming(volatile unsigned* input) {
    if (Acquire() == 0) return -18;
    const unsigned value = input[0];
    At<Word>(NFS_AT(bss_009C2984)) = value;
    Release();
    return 0;
}

__attribute__((noipa)) void AudioGroupRegistry::SetGroupParametersIncoming(volatile unsigned* input) {
    if (Acquire() == 0) return;
    const unsigned selector = input[0] & 0x0f000000u;
    auto* const slots = static_cast<void* volatile*>(ResidentBankSlots());
    auto* group = static_cast<AudioGroup*>(slots[0]);
    const unsigned second = input[2];
    const unsigned first = input[1];
    for (unsigned index = 0; index < ResidentBankCount; ++index) {
        void* volatile& slot = slots[index];
        if (index != 0) group = static_cast<AudioGroup*>(slot);
        if (group == nullptr) continue;
        if (Field<AudioGroupHeader*>(group, 0x18) == nullptr) continue;
        if ((Field<Word>(group, 0x14) & selector) == 0) continue;
        Field<Word>(group, 0x0c) = first;
        auto* const fresh = static_cast<AudioGroup*>(slot);
        Field<Word>(fresh, 0x10) = second;
    }
    Release();
}

void* AudioGroupRegistry::FindRecord(int index) {
    if (index < 0) return nullptr;
    AudioGroup* const group = GroupAt(ActiveSlot());
    auto* const block = Field<AudioGroupHeader*>(group, 0x18);
    const unsigned maximum = Field<Half>(block, 0x12);
    if (index > static_cast<int>(maximum)) return nullptr;
    const unsigned offsets = Field<Word>(group, 0x1c);
    const unsigned offset = At<Half>(offsets + static_cast<unsigned>(index) * 2u);
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(block) + offset * 4u);
}

} // namespace nfs::audio
