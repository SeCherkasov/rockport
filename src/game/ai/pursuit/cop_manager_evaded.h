#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::ai {
struct AICopManager;
namespace cop {
// This word is the original ESP+4 cell. The native callback lends it to the
// CRC/kind providers and reuses it for count, event and pending-name scratch.
struct EvadedArguments { volatile unsigned word; };
struct EscapedMessage {
    unsigned kind;
    unsigned unk_4;
    unsigned size;
    unsigned unk_c;
    void* sender;
};
struct EvasionMessages {
    EscapedMessage escaped;
    unsigned char control[0x20];
};
static_assert(sizeof(EvadedArguments) == 4);
static_assert(sizeof(EscapedMessage) == 0x14);
static_assert(offsetof(EvasionMessages, control) == 0x14);
static_assert(sizeof(EvasionMessages) == 0x34);

class EvadedOutcome {
public:
    EvadedOutcome(AICopManager& manager, EvadedArguments& arguments);
    unsigned Run();
private:
    void RecordEvasion();
    void PublishPathfinderControl();
    void ConstructMilestone();
    unsigned PublishSubjectEscape();
    static void ConstructMilestoneOperation(void*);
    static void ReleaseMilestoneCredit(void*);

    AICopManager& manager;
    EvadedArguments& arguments;
    void* pursuit;
    EvasionMessages messages;
    void* milestone;
    volatile bool milestoneCredit;
};
}  // namespace cop
}  // namespace nfs::ai
