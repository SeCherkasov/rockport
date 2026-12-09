#pragma once
#include "game/audio/banks/message_bank_slot_resolution.h"
namespace nfs::audio {
class MessageBankSlotConsistency final {
public:
    static unsigned* Clear(void* description);
    static int ReferencesResolved(const MessageBankSlotReference*, void* description);
    // The first original incoming word remains borrowed across entry callbacks.
    static unsigned Check(MessageBankResolvedSlot* slots, void* description);
    // Native register fronts: ESI; EAX plus S4; EBX plus S4, respectively.
    static unsigned* ClearEntry();
    static int ReferencesResolvedEntry(void* description);
    static unsigned CheckEntry(MessageBankResolvedSlot* slots);
private:
    typedef unsigned Word __attribute__((may_alias));
    static int ReferencesIncoming(const MessageBankSlotReference*, volatile Word* description);
    static unsigned CheckIncoming(void* description, volatile Word* slots);
};
}
