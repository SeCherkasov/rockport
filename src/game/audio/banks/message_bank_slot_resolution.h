#pragma once
#include <cstddef>
namespace nfs::audio {
struct __attribute__((may_alias)) MessageBankResolvedSlot {
    int value;
    unsigned short tableIndex;
    unsigned short bound;
    unsigned char source;
    unsigned char made;
    unsigned char unk_0a;
    unsigned char ready;
};
struct __attribute__((may_alias)) MessageBankSlotReference {
    unsigned short key;
    unsigned char index;
    unsigned char kind;
    signed char conditionCount;
};
static_assert(sizeof(unsigned) == 4 && sizeof(void*) == 4);
static_assert(sizeof(MessageBankResolvedSlot) == 12);
static_assert(offsetof(MessageBankResolvedSlot, tableIndex) == 4);
static_assert(offsetof(MessageBankResolvedSlot, bound) == 6);
static_assert(offsetof(MessageBankResolvedSlot, source) == 8);
static_assert(offsetof(MessageBankResolvedSlot, made) == 9);
static_assert(offsetof(MessageBankResolvedSlot, ready) == 11);
static_assert(offsetof(MessageBankSlotReference, kind) == 3);
static_assert(offsetof(MessageBankSlotReference, conditionCount) == 4);
class MessageBankSlotResolution final {
public:
    static int Resolve(MessageBankResolvedSlot*, const MessageBankSlotReference*, void* table);
    static int Settle(void* state, unsigned char* shape, void* extra, int wanted);
    // Original EAX=reference, ESI=slot, one stack table word, caller cleans.
    static int ResolveEntry(void* table);
private:
    typedef unsigned Word __attribute__((may_alias));
    static int ResolveIncoming(MessageBankResolvedSlot*, const MessageBankSlotReference*, volatile Word* table);
    static int SettleIncoming(volatile Word*);
};
}
