#include "game/audio/banks/aems_manager.h"
#include "game/containers/linked_list.h"
#include "game/audio/banks/bankslotsystem.h"
#include "game/audio/banks/sound_load_record.h"
#include "game/memory/legacy/memory.h"
#include "game/memory/runtime_memory.h"
#include "core/opaque.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"

#include <cstdlib>

namespace nfs::audio {

namespace {
unsigned PoolFlags() {
    return *OpaqueAt<volatile unsigned>(NFS_AT(data_008EE558));
}

unsigned BankCount() {
    return *OpaqueAt<volatile unsigned>(NFS_AT(bss_00912270, 0xa0));
}

void CheckBankCount(unsigned count) {
    // Retain the existing protection of the fixed 48-row load table.
    if (count > 48u) {
        std::abort();
    }
}

struct __attribute__((may_alias)) BankName {
    unsigned low;
    unsigned high;
};

struct Registration {
    BankSlotSystem* slots;
    BankSlotValue* value;
    volatile unsigned kind;
    volatile int number;
    volatile unsigned charged;
    volatile unsigned size;
    unsigned* remainingBudget;
};

void RegisterValues(void* payload) {
    auto& registration = *static_cast<Registration*>(payload);
    auto* const fields = static_cast<volatile BankSlotSystem*>(registration.slots);
    auto* const value = static_cast<volatile BankSlotValue*>(registration.value);
    auto* const budget = static_cast<volatile unsigned*>(registration.remainingBudget);
    if (registration.number <= 0) {
        return;
    }
    unsigned index = 0;
    for (;;) {
        const unsigned initialFlags = PoolFlags();
        value->index = static_cast<unsigned char>(index);
        value->kind = registration.kind;
        const unsigned largest = memory::HeapLargestFreeBlock(initialFlags);
        const unsigned size = registration.size;
        const unsigned flags = PoolFlags();
        void* block;
        if (__builtin_bit_cast(int, size) <= __builtin_bit_cast(int, largest)) {
            block = memory::HeapAlloc(size, (flags & 0xfu) + 0x1000u);
        } else {
            memory::HeapDumpPool(__builtin_bit_cast(int, flags), 0, 0x7fffffff);
            block = memory::HeapAlloc(size, 0x1000u);
        }

        const unsigned charged = registration.charged;
        const unsigned remaining = *budget - charged;
        *budget = remaining;
        value->charged = charged;
        value->size = size;
        BankSlotNode* const where = fields->head;
        value->block = block;
        value->cursor = block;
        BankSlotNode* const previous =
            static_cast<volatile BankSlotNode*>(where)->previous;
        value->budget = remaining;
        value->associatedRecord = nullptr;

        auto* const node = static_cast<BankSlotNode*>(
            containers::NodeList::CreateWordNode(9u,where, previous, registration.value));
        // This instantiation has its own overflow limit and native throw scope.
        CodeAt<void NFS_THISCALL(void*, unsigned)>(0x004cd000u)(
            registration.slots, 1u);
        const int number = registration.number;
        static_cast<volatile BankSlotNode*>(where)->previous = node;
        BankSlotNode* const before =
            static_cast<volatile BankSlotNode*>(node)->previous;
        static_cast<volatile BankSlotNode*>(before)->next = node;
        index += 1u;
        if (__builtin_bit_cast(int, index) >= number) {
            return;
        }
    }
}

void ResetRegistration(void* payload) {
    static_cast<Registration*>(payload)->value->Reset();
}
}  // namespace

void BankSlotValue::Reset() {
    auto* const fields = static_cast<volatile BankSlotValue*>(this);
    fields->kind = 0xffffffffu;
    fields->budget = 0;
    fields->block = nullptr;
    fields->cursor = nullptr;
    fields->index = 0;
    fields->associatedRecord = nullptr;
    fields->charged = 0;
    fields->size = 0;
    fields->reserved = 0;
}

void BankSlotNode::Reset() {
    value.Reset();
}

void BankSlotSystem::Initialize() {
    auto* const fields = static_cast<volatile BankSlotSystem*>(this);
    fields->head = static_cast<BankSlotNode*>(
        containers::NodeList::CreateRequiredSentinel(0x2c));
    fields->count = 0;
}

void BankSlotSystem::Register(unsigned kind, int number, unsigned charged,
                              unsigned size, unsigned& remainingBudget) {
    BankSlotValue value;
    value.Reset();
    Registration registration{
        this, &value, kind, number, charged, size, &remainingBudget};
    // Native 86c6e0 resets only this local value; it does not reclaim allocations.
    platform::RunWithRuntimeCleanup(RegisterValues, ResetRegistration, &registration);
}

BankSlotValue* BankSlotSystem::FindFree(unsigned wanted) {
    BankSlotNode* const sentinel = static_cast<volatile BankSlotSystem*>(this)->head;
    BankSlotNode* node = static_cast<volatile BankSlotNode*>(sentinel)->next;
    while (node != sentinel) {
        auto* const fields = static_cast<volatile BankSlotNode*>(node);
        if (fields->value.kind == wanted && fields->value.associatedRecord == nullptr) {
            return &node->value;
        }
        node = fields->next;
    }
    return nullptr;
}

void BankSlotSystem::Clear() {
    auto* const fields = static_cast<volatile BankSlotSystem*>(this);
    BankSlotNode* sentinel = fields->head;
    BankSlotNode* node = static_cast<volatile BankSlotNode*>(sentinel)->next;
    static_cast<volatile BankSlotNode*>(sentinel)->next = sentinel;
    sentinel = fields->head;
    static_cast<volatile BankSlotNode*>(sentinel)->previous = sentinel;
    const bool empty = node == fields->head;
    fields->count = 0;
    if (empty) {
        return;
    }
    do {
        BankSlotNode* const next = static_cast<volatile BankSlotNode*>(node)->next;
        node->Reset();
        memory::PoolFree(node, 0x2c, nullptr);
        node = next;
    } while (node != fields->head);
}

void BankSlotSystem::Destroy() {
    Clear();
    auto* const fields = static_cast<volatile BankSlotSystem*>(this);
    BankSlotNode* const sentinel = fields->head;
    if (sentinel != nullptr) {
        memory::PoolFree(sentinel, 0x2c, nullptr);
    }
    fields->head = nullptr;
}

void BankSlotSystem::ReleaseBanks() {
    unsigned count = BankCount();
    CheckBankCount(count);
    auto* const fields = static_cast<volatile BankSlotSystem*>(this);
    BankSlotNode* const sentinel = fields->head;
    BankSlotNode* node = static_cast<volatile BankSlotNode*>(sentinel)->next;
    if (node != sentinel) {
        do {
            auto* const slot = static_cast<volatile BankSlotNode*>(node);
            if (slot->value.reserved == 0) {
                auto* const record = static_cast<volatile SoundLoadRecord*>(
                    slot->value.associatedRecord);
                if (record != nullptr) {
                    const unsigned low = record->description.keyLow;
                    const unsigned high = record->description.keyHigh;
                    CheckBankCount(count);
                    for (int index = 0; index < __builtin_bit_cast(int, count); ++index) {
                        const unsigned address = SoundLoadListings::Address() + offsetof(AssetDescription, keyLow) +
                            static_cast<unsigned>(index) * 0x68u;
                        auto* const name = OpaqueAt<volatile BankName>(address);
                        if (name->low == low && name->high == high) {
                            ::nfs::audio::AemsManager::Global()->UnloadListing(index);
                            count = BankCount();
                            break;
                        }
                    }
                }
            }
            void* const block = slot->value.block;
            if (block != nullptr) {
                memory::HeapFree(block);
                count = BankCount();
            }
            node = slot->next;
        } while (node != fields->head);
    }
    Clear();
}

}  // namespace nfs::audio
