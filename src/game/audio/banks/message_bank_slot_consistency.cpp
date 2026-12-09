#include "game/audio/banks/message_bank_layout.h"
#include "game/audio/banks/message_bank_slot_consistency.h"
#include "game/audio/banks/message_bank_record_table.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
namespace nfs::audio {
namespace {
typedef unsigned AliasWord __attribute__((may_alias));
typedef unsigned char AliasByte __attribute__((may_alias));
struct __attribute__((may_alias)) Description {
    unsigned char unk_00[2];
    unsigned char kindAndCount;
    unsigned char markCount;
    unsigned char unk_04[4];
    unsigned char offsets[64];
};
struct __attribute__((may_alias)) Condition {
    unsigned char tag;
    unsigned char unk_01;
    unsigned char reference;
    unsigned char unk_03[5];
};
struct __attribute__((may_alias)) RecordSlot { unsigned serial; unsigned record; };
static_assert(offsetof(Description, markCount) == 3 && offsetof(Description, offsets) == 8);
static_assert(sizeof(Condition) == 8 && offsetof(Condition, reference) == 2);
static_assert(sizeof(RecordSlot) == 8 && offsetof(RecordSlot, record) == 4);
const volatile Description& Header(unsigned address) { return *reinterpret_cast<const volatile Description*>(address); }
const volatile MessageBankSlotReference& Rule(unsigned address) { return *reinterpret_cast<const volatile MessageBankSlotReference*>(address); }
const volatile Condition& Term(unsigned address) { return *reinterpret_cast<const volatile Condition*>(address); }
volatile MessageBankResolvedSlot& Slot(unsigned address) { return *reinterpret_cast<volatile MessageBankResolvedSlot*>(address); }
const volatile AliasWord* Marks(unsigned description) {
    return reinterpret_cast<const volatile AliasWord*>(MessageBankLayout::RecordTail(reinterpret_cast<void*>(description)));
}
using EntryFn = unsigned char*(void* record, int index);
}
__attribute__((noipa)) unsigned* MessageBankSlotConsistency::Clear(void* description) {
    const unsigned address = reinterpret_cast<unsigned>(description);
    auto* const table = const_cast<volatile AliasWord*>(Marks(address));
    unsigned index = 0;
    if (Header(address).markCount != 0) {
        do {
            const unsigned prior = table[index];
            (void)prior;
            table[index] = 0;
            const unsigned count = Header(address).markCount;
            ++index;
            if (index >= count) break;
        } while (true);
    }
    return const_cast<unsigned*>(table);
}
__attribute__((noipa)) int MessageBankSlotConsistency::ReferencesIncoming(
    const MessageBankSlotReference* reference, volatile Word* description) {
    const unsigned address = reinterpret_cast<unsigned>(reference);
    const int count = Rule(address).conditionCount;
    unsigned at = address + 0x0cu;
    for (int index = 0; index < count; ++index, at += sizeof(Condition)) {
        if (Term(at).tag != 0xffu) continue;
        const unsigned named = Term(at).reference;
        if (named == 0xffu || static_cast<signed char>(named) >= 0) continue;
        const auto* const table = Marks(description[0]);
        if (table && table[named & 0x7fu] == 0) return 0;
    }
    return 1;
}
int MessageBankSlotConsistency::ReferencesResolved(
    const MessageBankSlotReference* reference, void* description) {
    volatile Word held = reinterpret_cast<unsigned>(description);
    return ReferencesIncoming(reference, &held);
}
__attribute__((noipa)) unsigned MessageBankSlotConsistency::CheckIncoming(
    void* description, volatile Word* incomingSlots) {
    const unsigned shape = reinterpret_cast<unsigned>(description);
    auto* const marks = const_cast<volatile AliasWord*>(Marks(shape));
    Clear(description);
    unsigned lookupBase = incomingSlots[0];
    unsigned readyAddress = lookupBase + 0x0bu;
    for (unsigned index = 0; index != 12; ++index, readyAddress += sizeof(MessageBankResolvedSlot))
        *reinterpret_cast<volatile AliasByte*>(readyAddress) = 0;
    const unsigned count = Header(shape).kindAndCount >> 2;
    for (;;) {
        bool settled = true;
        unsigned slotAddress = lookupBase;
        for (unsigned index = 0; index != count; ++index, slotAddress += sizeof(MessageBankResolvedSlot)) {
            auto& slot = Slot(slotAddress);
            if (slot.ready != 0) continue;
            slot.ready = 1;
            const unsigned ruleAddress = shape + Header(shape).offsets[index] * 4u;
            const volatile auto& state = record_table_detail::TableState();
            const unsigned records = state.slotAddress;
            const int terms = Rule(ruleAddress).conditionCount;
            const int row = static_cast<short>(slot.tableIndex);
            const auto& recordSlot = *reinterpret_cast<const volatile RecordSlot*>(records + static_cast<unsigned>(row) * 8u);
            const unsigned record = recordSlot.record;
            const unsigned pick = slot.unk_0a;
            const int entryIndex = *reinterpret_cast<volatile AliasByte*>(lookupBase + 0x92u + pick);
            const unsigned entry = reinterpret_cast<unsigned>(::nfs::CodeAt<EntryFn>(0x008349d8u)(reinterpret_cast<void*>(record), entryIndex));
            if (!entry) return 0;
            unsigned at = ruleAddress + 0x0cu;
            for (int term = 0; term < terms; ++term, at += sizeof(Condition)) {
                const unsigned named = Term(at).reference;
                if (named == 0xffu || static_cast<signed char>(named) >= 0) continue;
                const unsigned tag = Term(at).tag;
                const unsigned mark = named & 0x7fu;
                if (tag == 0xffu) {
                    const unsigned held = marks[mark];
                    if (held == 0) {
                        settled = false;
                        slot.ready = 0;
                    } else {
                        const unsigned bit = *reinterpret_cast<volatile AliasByte*>(entry + static_cast<unsigned>(term));
                        if ((held & (1u << (bit & 31u))) == 0) return 0;
                    }
                } else if (tag == 0xfeu) {
                    const unsigned bit = *reinterpret_cast<volatile AliasByte*>(entry + static_cast<unsigned>(term));
                    marks[mark] = 1u << (bit & 31u);
                }
            }
            lookupBase = incomingSlots[0];
        }
        if (settled) return 1;
    }
}
}
