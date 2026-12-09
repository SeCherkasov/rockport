#include "game/audio/banks/message_bank_queue_storage.h"
#include "game/audio/banks/message_bank_cache.h"
#include "game/audio/banks/message_bank_layout.h"
#include <cstddef>

namespace nfs::audio {

struct __attribute__((may_alias)) MessageBankCache::AdmissionFrame {
    volatile Word first;
    volatile Word second;
};

namespace {
struct __attribute__((may_alias)) BankPayload {
    volatile unsigned char kind;
    volatile unsigned char subkind;
    unsigned char unk02[6];
    volatile unsigned char first;
    volatile unsigned char second;
    unsigned char unk0a[12];
    volatile unsigned short orderTag;
};
struct __attribute__((may_alias)) SubjectTag {
    unsigned char unk00[4];
    volatile unsigned short orderTag;
};
using message_bank_queue::CachedPair;
struct __attribute__((may_alias)) Probe {
    unsigned char unk00[2];
    volatile unsigned char second;
    volatile unsigned char first;
};
static_assert(offsetof(BankPayload, orderTag) == 0x16);
static_assert(offsetof(SubjectTag, orderTag) == 4);
static_assert(offsetof(BankPayload, first) == 8);
static_assert(offsetof(BankPayload, second) == 9);
static_assert(offsetof(Probe, second) == 2 && offsetof(Probe, first) == 3);
using message_bank_queue::CachedPairs;
}

__attribute__((noipa)) int MessageBankCache::IsBelowIncoming(volatile Word* input) {
    void* slot; // Only read after successful Find, as in the native scratch.
    if (Find(reinterpret_cast<void*>(input[0]), &slot) == 0) return 0;
    const auto* const subject = reinterpret_cast<SubjectTag*>(input[1]);
    const auto* const payload = static_cast<BankPayload*>(static_cast<CachedPair*>(slot)->payload);
    return subject->orderTag < payload->orderTag ? 1 : 0;
}

int MessageBankCache::FindIncoming(volatile Word* input) {
    const auto* const probe = reinterpret_cast<const Probe*>(input[0]);
    for (unsigned index = 0; index < message_bank_queue::kChannelCount; ++index) {
        CachedPair* const slot = CachedPairs() + index;
        auto* const held = static_cast<BankPayload*>(slot->payload);
        if (held == nullptr) continue;
        unsigned second = held->second;
        asm volatile("" : "+r"(second) : : "memory");
        if (second != probe->second) continue;
        unsigned first = held->first;
        asm volatile("" : "+r"(first) : : "memory");
        if (first != probe->first) continue;
        // The original second incoming word is read only after a match.
        auto* const destination = reinterpret_cast<volatile Word*>(input[1]);
        *destination = reinterpret_cast<unsigned>(slot);
        return 1;
    }
    return 0;
}

int MessageBankCache::AdmitWithFrame(void* record, unsigned route,
                                    AdmissionFrame* frame) {
    static_assert(sizeof(AdmissionFrame) == 8);
    auto* const payload = static_cast<BankPayload*>(record);
    if (payload->kind != 3u || payload->subkind != 0x12u) return 0;
    MessageBankLayout::SplitShapeBytes(record, const_cast<Word*>(&frame->first),
                    const_cast<Word*>(&frame->second));
    for (unsigned index = 0; index < message_bank_queue::kChannelCount; ++index) {
        auto* const held = static_cast<BankPayload*>(CachedPairs()[index].payload);
        if (held == nullptr) continue;
        const unsigned second = held->second;
        if (second != frame->second) continue;
        const unsigned first = held->first;
        if (first == frame->first) return 0;
    }
    int taken = 0;
    for (unsigned index = 0; index < message_bank_queue::kChannelCount; ++index) {
        CachedPair* const slot = CachedPairs() + index;
        if (slot->payload == nullptr) {
            slot->payload = payload;
            slot->route = route;
            taken = 1;
            break;
        }
    }
    // A supported, nonduplicate record blanks its route even when all slots are full.
    InvalidateRoute(route);
    return taken;
}

int MessageBankCache::Admit(void* payload, unsigned route) {
    AdmissionFrame frame;
    return AdmitWithFrame(payload, route, &frame);
}

void MessageBankCache::Reset() {
    for (unsigned index = 0; index < message_bank_queue::kChannelCount; ++index) {
        CachedPair* const slot = CachedPairs() + index;
        slot->payload = nullptr;
        slot->route = 0;
    }
}

} // namespace nfs::audio
