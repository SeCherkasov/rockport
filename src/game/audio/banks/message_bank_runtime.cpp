#include "game/audio/banks/message_bank_queue_storage.h"
#include "game/audio/banks/message_bank_callback_storage.h"
#include "game/audio/banks/message_bank_runtime.h"
#include "game/audio/banks/message_bank_cache.h"
#include "game/audio/banks/message_bank_record_table.h"
#include "platform/threads.h"
#include "core/original_data/location.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::audio::message_bank_queue {
alignas(16) constinit QueueStorage messageBankQueue{};
}

namespace nfs::audio {
namespace {
typedef unsigned AliasWord __attribute__((may_alias));
typedef unsigned char AliasByte __attribute__((may_alias));
typedef void* AliasPointer __attribute__((may_alias));
typedef MessageBankRuntime::AllocateHook* AliasAllocate __attribute__((may_alias));
static_assert(sizeof(void*) == 4 && sizeof(unsigned) == 4);
static_assert(sizeof(MessageBankRuntime::AllocateHook*) == 4);
static_assert(sizeof(MessageBankRuntime::ReleaseHook*) == 4);
volatile AliasPointer& PrimaryObject() {
    return *reinterpret_cast<volatile AliasPointer*>(NFS_AT(bss_009C29D8));
}
volatile AliasPointer& SecondaryObject() {
    return *reinterpret_cast<volatile AliasPointer*>(NFS_AT(bss_009C29D4));
}
volatile AliasByte& PrimaryCreated() {
    return *reinterpret_cast<volatile AliasByte*>(NFS_AT(bss_009C29DD));
}
volatile AliasByte& SecondaryCreated() {
    return *reinterpret_cast<volatile AliasByte*>(NFS_AT(bss_009C29DC));
}
volatile AliasPointer& RegistryMutex() {
    return *reinterpret_cast<volatile AliasPointer*>(NFS_AT(bss_009C29CC));
}
volatile AliasWord& StartupUnknownWord() {
    return *reinterpret_cast<volatile AliasWord*>(NFS_AT(bss_009C29E4));
}
volatile AliasByte& Started() {
    return *reinterpret_cast<volatile AliasByte*>(NFS_AT(bss_009C29DE));
}
volatile AliasWord& Signature() {
    return *reinterpret_cast<volatile AliasWord*>(NFS_AT(bss_009C2C0C));
}
volatile AliasAllocate& AllocationHook() {
    return *reinterpret_cast<volatile AliasAllocate*>(NFS_AT(bss_009C2BF8));
}
} // namespace

__attribute__((noipa)) int MessageBankRuntime::Initialize() {
    void* const primary = PrimaryObject();
    if (primary == nullptr) {
        PrimaryObject() = CreatePrimary(SecondaryObject());
        PrimaryCreated() = 1;
    } else if (SecondaryObject() == nullptr) {
        SecondaryObject() = ::nfs::audio::MessageBankRuntime::CreateSecondary(primary);
        SecondaryCreated() = 1;
    }
    RegistryMutex() = platform::CreateMutex(nullptr, 0, nullptr);
    StartupUnknownWord() = 0;
    Started() = 1;
    return 0;
}

__attribute__((noipa)) void MessageBankRuntime::Shutdown() {
    if (Signature() != 0x01789a34u) return;
    Signature() = 0;
    MessageDelivery().client = 0;
    MessageDelivery().reply = 0;
    MessageDelivery().notify = nullptr;
    MessageDelivery().filter = 0;
    MessageDelivery().refill = 0;
    record_table_detail::ResetState();
    MessageBankCache::Reset();
}

__attribute__((noipa)) MessageBankRuntime::ReleaseHook*
MessageBankRuntime::ConfigureIncoming(volatile Word* input) {
    AllocationHook() = reinterpret_cast<AllocateHook*>(input[0]);
    ReleaseHook* const release = reinterpret_cast<ReleaseHook*>(input[1]);
    MessageSpeech().release = release;
    return release;
}

__attribute__((noipa)) void MessageBankRuntime::ResetSlots() {
    auto* slot = message_bank_queue::PendingPairs();
    for (unsigned index = 0; index != message_bank_queue::kChannelCount; ++index, ++slot) {
        auto& tag = slot->Key();
        const unsigned short priorTag = tag;
        tag = static_cast<unsigned short>(priorTag | 0xffffu);
        const unsigned priorRepeats = slot->repeats;
        slot->repeats = priorRepeats & 0u;
    }
}
} // namespace nfs::audio
