#include "game/audio/banks/message_bank_condition_evaluation.h"
#include "game/audio/banks/message_bank_records.h"
#include "game/audio/banks/message_bank_layout.h"
namespace nfs::audio {
namespace {
typedef unsigned AliasWord __attribute__((may_alias));
typedef unsigned char AliasByte __attribute__((may_alias));
struct __attribute__((may_alias)) ConditionHeader {
    unsigned char unk_00[4];
    signed char count;
};
static_assert(offsetof(ConditionHeader, count) == 4);
const volatile ConditionHeader& Header(unsigned address) {
    return *reinterpret_cast<const volatile ConditionHeader*>(address);
}
const volatile MessageBankCondition& Condition(unsigned address) {
    return *reinterpret_cast<const volatile MessageBankCondition*>(address);
}
const volatile AliasWord* Words(unsigned address) {
    return reinterpret_cast<const volatile AliasWord*>(address);
}
unsigned Byte(unsigned address) {
    return *reinterpret_cast<const volatile AliasByte*>(address);
}
}
__attribute__((noipa)) int MessageBankConditionEvaluation::EvaluateIncoming(void* block, volatile Word* incoming) {
    const unsigned base = reinterpret_cast<unsigned>(block);
    const int count = Header(base).count;
    unsigned conditionAddress = base + 8u;
    for (int index = 0; index < count; ++index, conditionAddress += sizeof(MessageBankCondition)) {
        const unsigned key = Byte(incoming[2] + static_cast<unsigned>(index));
        if (key >= 32u) return 0;
        const unsigned selector = Condition(conditionAddress).selector;
        const unsigned bit = 1u << key;
        if ((Condition(conditionAddress).bits & bit) == 0) return 0;
        if (selector == 0 || selector == 0xfeu) continue;
        if (selector != 0xffu) {
            if ((Words(incoming[1])[selector] & bit) == 0) return 0;
            continue;
        }
        const unsigned extra = Condition(conditionAddress).extra;
        if (static_cast<signed char>(extra) < 0) {
            const unsigned table = reinterpret_cast<unsigned>(MessageBankLayout::RecordTail(reinterpret_cast<void*>(incoming[0])));
            if ((Words(table)[extra & 0x7fu] & bit) == 0) return 0;
            continue;
        }
        // The probe is a DWORD copy, not the pointer it might resemble.
        unsigned probe = Words(incoming[1])[0];
        // Native initializes only the probe; ReadTableEnd supplies the output on success.
        void* found;
        if (MessageBankRecords::ReadTableEnd(&probe, &found) == 0) return 0;
        if (key != Byte(reinterpret_cast<unsigned>(found) + extra)) return 0;
    }
    return 1;
}
__attribute__((noipa)) int MessageBankConditionEvaluation::SlotsIncoming(void* shape, volatile Word* incoming) {
    const unsigned base = reinterpret_cast<unsigned>(shape);
    const unsigned table = reinterpret_cast<unsigned>(MessageBankLayout::HeaderEnd(shape));
    const unsigned count = static_cast<unsigned char>(Header(base).count) & 0x7fu;
    if (count == 0) return 1;
    unsigned slot = incoming[0] + 0x0cu;
    for (unsigned index = 0; index < count; ++index, slot += 8u) {
        const unsigned value = Byte(slot);
        if (value == 0 || value == 0xffu || value == 0xfeu) continue;
        const unsigned needed = Words(table)[index];
        const unsigned allowed = incoming[1];
        if ((Words(allowed)[value] & needed) == 0) return 0;
    }
    return 1;
}
}
