#include "game/audio/banks/message_bank_callback_storage.h"
#include "game/audio/banks/message_bank_storage.h"
#include "game/audio/banks/message_bank_runtime.h"
#include "game/audio/banks/message_bank_cache.h"
#include "game/audio/banks/message_bank_records.h"
#include "game/audio/banks/message_bank_layout.h"
#include "game/audio/queues/channel_messages.h"
#include "game/audio/queues/channel_slots.h"
#include "game/audio/registry/audio_group_registry_slots.h"
#include "game/audio/runtime/audio_runtime_session.h"
#include "game/thread/semaphore.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::audio {
void SeedScrambleTables_834846(int);
void* NFS_THISCALL Construct_834f6a(void*, void*);

namespace {
using Allocate = void*(unsigned bytes);
using Byte = unsigned char __attribute__((may_alias));
using Half = unsigned short __attribute__((may_alias));
using Word = unsigned __attribute__((may_alias));

template<class T> volatile T& RegistryField(Address address) {
    return *reinterpret_cast<volatile T*>(address);
}
thread::Semaphore* volatile& RegistrySemaphore() {
    return RegistryField<thread::Semaphore*>(::nfs::audio::kAudioGroupRegistrySemaphore.Address());
}
volatile Byte& RegistryOpen() {
    return RegistryField<Byte>(::nfs::audio::kAudioGroupRegistryOpen.Address());
}
template<class T> T Read(unsigned address) {
    return *reinterpret_cast<const volatile T*>(address);
}

} // namespace

__attribute__((noipa)) int AudioRuntimeSession::StartIncoming(volatile unsigned* input) {
    auto* const allocate = RegistryField<MessageBankRuntime::AllocateHook*>(NFS_AT(bss_009C2BF8));
    *reinterpret_cast<volatile Byte*>(NFS_AT(data_0090D284, 4)) = 0x53;
    if (allocate == nullptr) return 0;
    if (MessageSpeech().release == nullptr) return 0;

    const unsigned client = input[0];
    const unsigned argument = input[2];
    MessageDelivery().client = client;
    // Publishing client can overlap the caller's second argument.
    const unsigned seedBits = input[1];
    const int seed = __builtin_bit_cast(int, seedBits);
    MessageDelivery().reply = 0;
    MessageDelivery().notify = nullptr;
    MessageDelivery().filter = 0;
    MessageDelivery().refill = 0;
    RegistryField<int>(NFS_AT(bss_009C2BF4)) = seed;
    RegistryField<Word>(NFS_AT(bss_009C29F4)) = argument;
    RegistryField<decltype(&AudioChannelMessages::Post)>(NFS_AT(bss_009C2C20)) =
        &AudioChannelMessages::Post;

    SeedScrambleTables_834846(seed);
    MessageBankStorage::InitializeChannels();
    AudioChannelSlots::SetClockOffset(0);
    auto* const channelProbeWords = reinterpret_cast<volatile Word*>(NFS_AT(bss_009C29F8));
    for (unsigned i = 0; i != 8; ++i) channelProbeWords[i] = 0;
    MessageBankCache::Reset();
    MessageBankRuntime::ResetSlots();
    CodeAt<void()>(0x0083267au)();
    MessageBankStorage::InitializeResidents();
    RegistryField<Word>(NFS_AT(bss_009C2C0C)) = 0x01789a34u;
    return 1;
}

int AudioRuntimeSession::OpenRegistry() {
    thread::Semaphore* semaphore = RegistrySemaphore();
    if (semaphore == nullptr) {
        Allocate* const allocate = RegistryField<Allocate*>(NFS_AT(bss_009C2988));
        thread::Semaphore* made = nullptr;
        if (allocate != nullptr) {
            void* const block = allocate(8);
            if (block != nullptr) {
                Construct_834f6a(block, reinterpret_cast<void*>(1));
                made = static_cast<thread::Semaphore*>(block);
            }
        }
        RegistrySemaphore() = made;
        semaphore = made;
    }

    const unsigned char previous = RegistryOpen();
    RegistryOpen() = 1;
    volatile unsigned deadline = 0;
    const int reply = thread::Semaphore::WaitUntil(semaphore, &deadline);
    // This same escaped scratch word receives the native success predicate.
    deadline = reply == 0 ? 1 : 0;
    if (reply != 0) {
        RegistryOpen() = previous;
        return -18;
    }

    semaphore = RegistrySemaphore();
    for (void* volatile& slot : ResidentBankSlots()) slot = nullptr;
    RegistryOpen() = 1;
    RegistryField<Byte>(::nfs::audio::kAudioGroupRegistrySuspended.Address()) = 0;
    RegistryField<Word>(NFS_AT(bss_009C299C)) = 0;
    RegistryField<Word>(NFS_AT(bss_009C2998)) = 0;
    RegistryField<Word>(NFS_AT(bss_009C2994)) = 0;
    RegistryField<Word>(NFS_AT(bss_009C2990)) = 0;
    RegistryField<void*>(::nfs::audio::ActiveBankAddress()) = nullptr;
    thread::Semaphore::Release(semaphore, 1);
    return 0;
}

unsigned AudioRuntimeSession::RegistryGate() {
    return RegistryOpen();
}

__attribute__((noipa)) void AudioRuntimeSession::ForwardIncoming(volatile unsigned* input) {
    if (MessageDelivery().notify == nullptr) return;
    unsigned kind;
    // Native passes an unwritten stack word to Kind. Declare its raw incoming
    // bits to the compiler without inventing an initial value or a store.
    asm volatile("" : "=m"(kind));
    void* const initialProbe = reinterpret_cast<void*>(input[0]);
    MessageBankRecords::ReadKind(initialProbe, &kind);

    const unsigned record = input[1];
    const unsigned index = input[2];
    unsigned left = Read<Byte>(record + 7);
    const unsigned offset = Read<Half>(record + 0xcu + index * 2u);
    const unsigned padding = Read<Byte>(record + 6);
    unsigned cursor = record + 0xeu + ((padding * 2u + 3u) & ~3u);
    const void* const entries = reinterpret_cast<const void*>(record + offset * 4u);
    if (left == 0) return;

    do {
        const unsigned entryKind = Read<Byte>(cursor);
        const unsigned slot = Read<Byte>(cursor - 1);
        if ((entryKind == 0 || entryKind == 3) && MessageBankLayout::MentionsSlot(entries, slot) != 0) {
            const unsigned heldKind = *static_cast<volatile unsigned*>(&kind);
            const unsigned table = input[3];
            const unsigned second = Read<Word>(table + slot * 4u);
            const unsigned first = Read<Byte>(cursor - 2);
            void* const probe = reinterpret_cast<void*>(input[0]);
            MessageRecordNotification* const notify = MessageDelivery().notify;
            notify(probe, first, second, heldKind);
        }
        cursor += 3;
        --left;
    } while (left != 0);
}

} // namespace nfs::audio
