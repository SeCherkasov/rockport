#include "game/audio/banks/message_bank_queue_storage.h"
#include "game/audio/banks/message_bank_cache.h"
#include "game/audio/banks/message_bank_records.h"
#include <cstddef>

namespace nfs::audio {

struct __attribute__((may_alias)) MessageBankRecords::LookupFrame {
    volatile Word cached;
};

namespace {
typedef unsigned Word __attribute__((may_alias));
typedef unsigned short Half __attribute__((may_alias));
struct __attribute__((may_alias)) Payload {
    unsigned char unk00[9];
    volatile unsigned char kind;
    unsigned char unk0a[6];
    volatile unsigned short entryCount;
    unsigned char unk12[2];
    volatile unsigned short count;
    unsigned char unk16[2];
};
using message_bank_queue::CachedPair;
static_assert(offsetof(Payload, kind) == 9);
static_assert(offsetof(Payload, entryCount) == 0x10);
static_assert(offsetof(Payload, count) == 0x14);
static_assert(sizeof(Payload) == 0x18);

unsigned Address(const void* pointer) {
    return reinterpret_cast<unsigned>(pointer);
}
volatile Half& HalfAt(unsigned address) {
    return *reinterpret_cast<volatile Half*>(address);
}
}

void* MessageBankRecords::FindIncoming(volatile Word* input, LookupFrame* frame) {
    static_assert(sizeof(LookupFrame) == 4);
    // The pointer is held across the cache lookup; only its key bytes are read later.
    void* const probe = reinterpret_cast<void*>(input[0]);
    if (MessageBankCache::Find(probe, reinterpret_cast<void**>(
            const_cast<Word*>(&frame->cached))) == 0) return nullptr;
    auto* const cached = reinterpret_cast<CachedPair*>(frame->cached);
    auto* const payload = static_cast<Payload*>(cached->payload);
    const int count = payload->entryCount;
    if (count <= 0) return nullptr;
    const unsigned short key = HalfAt(Address(probe));
    const unsigned base = Address(payload);
    unsigned cursor = base + 0x18u;
    for (int seen = 0; seen < count; ++seen, cursor += 2u) {
        const unsigned offset = HalfAt(cursor);
        const unsigned record = base + offset * 4u;
        if (HalfAt(record) == key) return reinterpret_cast<void*>(record);
    }
    return nullptr;
}

int MessageBankRecords::RouteIncoming(volatile Word* input, LookupFrame* frame) {
    void* const probe = reinterpret_cast<void*>(input[0]);
    if (MessageBankCache::Find(probe, reinterpret_cast<void**>(
            const_cast<Word*>(&frame->cached))) == 0) return 0;
    auto* const cached = reinterpret_cast<CachedPair*>(frame->cached);
    const unsigned route = cached->route;
    auto* const destination = reinterpret_cast<volatile Word*>(input[1]);
    *destination = route;
    return 1;
}

int MessageBankRecords::KindIncoming(volatile Word* input, LookupFrame* frame) {
    void* const probe = reinterpret_cast<void*>(input[0]);
    if (MessageBankCache::Find(probe, reinterpret_cast<void**>(
            const_cast<Word*>(&frame->cached))) == 0) return 0;
    auto* const cached = reinterpret_cast<CachedPair*>(frame->cached);
    auto* const payload = static_cast<Payload*>(cached->payload);
    const unsigned kind = payload->kind;
    auto* const destination = reinterpret_cast<volatile Word*>(input[1]);
    *destination = kind;
    return 1;
}

int MessageBankRecords::TableEndIncoming(volatile Word* input, LookupFrame* frame) {
    void* const probe = reinterpret_cast<void*>(input[0]);
    if (MessageBankCache::Find(probe, reinterpret_cast<void**>(
            const_cast<Word*>(&frame->cached))) == 0) return 0;
    auto* const cached = reinterpret_cast<CachedPair*>(frame->cached);
    auto* const payload = static_cast<Payload*>(cached->payload);
    const unsigned count = payload->entryCount;
    const unsigned span = (count * 2u + 3u) & ~3u;
    const unsigned end = Address(payload) + span + 0x18u;
    auto* const destination = reinterpret_cast<volatile Word*>(input[1]);
    *destination = end;
    return 1;
}

unsigned MessageBankRecords::CountIncoming(volatile Word* input, LookupFrame* frame) {
    void* const probe = reinterpret_cast<void*>(input[0]);
    if (MessageBankCache::Find(probe, reinterpret_cast<void**>(
            const_cast<Word*>(&frame->cached))) == 0) return 0;
    auto* const cached = reinterpret_cast<CachedPair*>(frame->cached);
    auto* const payload = static_cast<Payload*>(cached->payload);
    return payload->count;
}

} // namespace nfs::audio
