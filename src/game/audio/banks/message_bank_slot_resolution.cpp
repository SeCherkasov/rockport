#include "game/audio/banks/message_bank_layout.h"
#include "game/audio/banks/message_bank_slot_consistency.h"
#include "game/audio/banks/message_bank_slot_resolution.h"
#include "game/audio/banks/message_bank_record_table.h"
#include "core/original.h"
namespace nfs::audio {
// Accepted downstream slot-offering protocol, unchanged by this owner.
int OfferToSlots_833382(void* sender, void* request, void* handler, void* description, void* masks);
namespace {
typedef unsigned AliasWord __attribute__((may_alias));
typedef unsigned short AliasHalf __attribute__((may_alias));
typedef unsigned char AliasByte __attribute__((may_alias));
struct __attribute__((may_alias)) SolverState {
    MessageBankResolvedSlot slots[12];
    unsigned char slotCount;
    unsigned char source;
};
struct __attribute__((may_alias)) Description {
    unsigned char unk_00[2];
    unsigned char kindAndCount;
    unsigned char unk_03[5];
    unsigned char offsets[12];
};
struct __attribute__((may_alias)) Condition {
    unsigned char tag;
    unsigned char unk_01;
    unsigned char reference;
    unsigned char unk_03[5];
};
static_assert(offsetof(SolverState, slotCount) == 0x90);
static_assert(offsetof(SolverState, source) == 0x91);
static_assert(offsetof(Description, offsets) == 8);
static_assert(sizeof(Condition) == 8 && offsetof(Condition, reference) == 2);
volatile SolverState& State(unsigned address) { return *reinterpret_cast<volatile SolverState*>(address); }
const volatile Description& Header(unsigned address) { return *reinterpret_cast<const volatile Description*>(address); }
const volatile MessageBankSlotReference& Reference(unsigned address) { return *reinterpret_cast<const volatile MessageBankSlotReference*>(address); }
volatile MessageBankResolvedSlot& Slot(unsigned address) { return *reinterpret_cast<volatile MessageBankResolvedSlot*>(address); }
const volatile AliasWord* References(unsigned shape) {
    return reinterpret_cast<const volatile AliasWord*>(::nfs::audio::MessageBankLayout::RecordTail(reinterpret_cast<const void*>(shape)));
}
}
__attribute__((noipa)) int MessageBankSlotResolution::ResolveIncoming(
    MessageBankResolvedSlot* output, const MessageBankSlotReference* input, volatile Word* table) {
    auto& answer = *static_cast<volatile MessageBankResolvedSlot*>(output);
    auto& reference = *static_cast<const volatile MessageBankSlotReference*>(input);
    const unsigned kind = reference.kind;
    const unsigned key = reference.key;
    const unsigned index = reference.index;
    volatile int found = -1;
    answer.bound = 0xffffu;
    answer.value = -1;
    answer.tableIndex = 0xffffu;
    if (kind == 0) {
        const short slot = MessageBankRecordTable::FindFirst(key, const_cast<int*>(&found));
        answer.tableIndex = static_cast<unsigned short>(slot);
        const auto low = *reinterpret_cast<volatile AliasHalf*>(&found);
        answer.value = static_cast<short>(low);
    } else if (kind == 1) {
        const unsigned address = table[0] + index * 4u;
        const unsigned tie = *reinterpret_cast<volatile AliasHalf*>(address);
        const short slot = MessageBankRecordTable::FindPair(key, tie, const_cast<int*>(&found));
        answer.tableIndex = static_cast<unsigned short>(slot);
        answer.value = found;
    } else if (kind == 2) {
        int carried = -1;
        const int slot = MessageBankRecordTable::FindFirst(key, const_cast<int*>(&found));
        const unsigned address = table[0] + index * 4u;
        const unsigned bound = *reinterpret_cast<volatile AliasWord*>(address);
        if (MessageBankRecordTable::AboveBound(slot, bound) != 0) {
            const unsigned short half = *reinterpret_cast<volatile AliasHalf*>(address);
            carried = found;
            answer.bound = half;
        }
        answer.tableIndex = static_cast<unsigned short>(slot);
        answer.value = carried;
    } else return 0;
    return answer.value >= 0 ? 1 : 0;
}
int MessageBankSlotResolution::Resolve(MessageBankResolvedSlot* slot,
    const MessageBankSlotReference* reference, void* table) {
    volatile Word heldTable = reinterpret_cast<unsigned>(table);
    return ResolveIncoming(slot, reference, &heldTable);
}
__attribute__((noipa)) int MessageBankSlotResolution::SettleIncoming(volatile Word* input) {
    unsigned shape = input[1];
    const unsigned packed = Header(shape).kindAndCount;
    const unsigned slots = packed >> 2;
    if (slots > 12) return 0;
    const unsigned kind = packed & 3u;
    if (kind == 1) { if (input[3] != 2u) return 0; }
    else if (kind == 2) { if (input[3] == 2u) return 0; }
    else if (kind != 0) return 0;
    MessageBankSlotConsistency::Clear(reinterpret_cast<void*>(shape));
    State(input[0]).slotCount = static_cast<unsigned char>(slots);
    unsigned passes = 200;
    for (;;) {
        if (passes == 0) return 0;
        --passes;
        bool settled = true;
        unsigned slotAddress = 0;
        if (slots != 0) slotAddress = input[0];
        for (unsigned index = 0; index != slots; ++index) {
            const unsigned entryAddress = shape + Header(shape).offsets[index] * 4u;
            const auto& entry = Reference(entryAddress);
            bool deferred = false;
            int count = entry.conditionCount;
            unsigned at = entryAddress + 0x0cu;
            for (int step = 0; step < count; ++step, at += sizeof(Condition)) {
                const auto& condition = *reinterpret_cast<const volatile Condition*>(at);
                if (condition.tag == 0xffu) {
                    const unsigned named = condition.reference;
                    if (named != 0xffu && static_cast<signed char>(named) < 0) {
                        const auto* refs = References(input[1]);
                        if (refs && refs[named & 0x7fu] == 0) {
                            settled = false;
                            deferred = true;
                            break;
                        }
                    }
                }
                count = entry.conditionCount;
            }
            auto& slot = Slot(slotAddress);
            if (!deferred && slot.ready == 0) {
                const unsigned char source = State(input[0]).source;
                void* const extra = reinterpret_cast<void*>(input[2]);
                slot.source = source;
                if (Resolve(reinterpret_cast<MessageBankResolvedSlot*>(slotAddress),
                            reinterpret_cast<const MessageBankSlotReference*>(entryAddress), extra) == 0) return 0;
                void* const freshExtra = reinterpret_cast<void*>(input[2]);
                void* const freshShape = reinterpret_cast<void*>(input[1]);
                void* const freshState = reinterpret_cast<void*>(input[0]);
                const int made = OfferToSlots_833382(freshState, freshShape,
                    reinterpret_cast<void*>(slotAddress), reinterpret_cast<void*>(entryAddress), freshExtra);
                if (made == 0) return 0;
                slot.made = static_cast<unsigned char>(made);
                slot.ready = 1;
            }
            slotAddress += sizeof(MessageBankResolvedSlot);
            if (index + 1u != slots) shape = input[1];
        }
        if (settled) return passes != 0 ? 1 : 0;
        shape = input[1];
    }
}
}
