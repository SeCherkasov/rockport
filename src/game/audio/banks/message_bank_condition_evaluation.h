#pragma once
#include <cstddef>
namespace nfs::audio {
// Condition bits and selector belong to this eight-byte on-disk row.
struct __attribute__((may_alias)) MessageBankCondition {
    unsigned bits;
    unsigned char selector;
    unsigned char unk_05;
    unsigned char extra;
    unsigned char unk_07;
};
static_assert(sizeof(unsigned) == 4 && sizeof(void*) == 4);
static_assert(sizeof(MessageBankCondition) == 8);
static_assert(offsetof(MessageBankCondition, selector) == 4);
static_assert(offsetof(MessageBankCondition, extra) == 6);
class MessageBankConditionEvaluation final {
public:
    static int Evaluate(void* block, void* record, const unsigned* masks, const unsigned char* keys);
    static int SlotsAllowed(void* shape, const unsigned char* record, const unsigned* allowed);
    // EAX holds the block/shape; respectively three and two original stack words.
    static int EvaluateEntry(void* record, const unsigned* masks, const unsigned char* keys);
    static int SlotsAllowedEntry(const unsigned char* record, const unsigned* allowed);
private:
    typedef unsigned Word __attribute__((may_alias));
    static int EvaluateIncoming(void* block, volatile Word* incoming);
    static int SlotsIncoming(void* shape, volatile Word* incoming);
};
}
