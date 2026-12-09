#include "game/audio/banks/message_bank_queue_storage.h"
#include "game/audio/banks/message_bank_cache.h"
#include "core/hook.h"
#include <cstddef>

namespace nfs::audio {
namespace {
using message_bank_queue::CachedPair;
struct __attribute__((may_alias)) RowHeader {
    unsigned char unk_00[0x10];
    unsigned short headerWords;
    unsigned char rowLength;
};
static_assert(sizeof(void*) == 4 && sizeof(unsigned) == 4 && sizeof(unsigned short) == 2);
static_assert(offsetof(RowHeader, headerWords) == 0x10);
static_assert(offsetof(RowHeader, rowLength) == 0x12);

volatile RowHeader& Header(void* record) {
    return *static_cast<volatile RowHeader*>(record);
}
unsigned char* Advance(void* base, unsigned offset) {
    return reinterpret_cast<unsigned char*>(reinterpret_cast<unsigned>(base) + offset);
}

// The row address is held from the matching payload, independently of later
// cache-pair mutations caused by the row writes themselves.
unsigned char* RowStart(void* record) {
    const unsigned span = (Header(record).headerWords * 2u + 3u) & ~3u;
    return Advance(record, span + 0x18u);
}

unsigned InvalidateRow(CachedPair& pair, unsigned char* row) {
    unsigned index = 0;
    unsigned length;
    do {
        *static_cast<volatile unsigned char*>(Advance(row, index)) = 0xffu;
        void* const current = pair.payload;
        length = Header(current).rowLength;
        // The fresh length belongs to this store, before advancing the cursor.
        asm volatile("" : "+r"(length) : : "memory");
        ++index;
    } while (static_cast<int>(index) < static_cast<int>(length));
    return length;
}
} // namespace

// 832C1D..832C64: one borrowed route word, eight pairs, and the native final
// EAX result. Empty/nonmatching/zero-length final pairs retain payload bits;
// a filled final pair leaves its last fresh zero-extended row length instead.
__attribute__((noipa, force_align_arg_pointer)) unsigned
MessageBankCache::InvalidateRouteIncoming(volatile Word* input) {
    CachedPair* const pairs = message_bank_queue::CachedPairs();
    unsigned reply = 0;
    for (unsigned index = 0; index < message_bank_queue::kChannelCount; ++index) {
        CachedPair& pair = pairs[index];
        void* const record = pair.payload;
        reply = reinterpret_cast<unsigned>(record);
        if (record == nullptr) continue;
        unsigned route = pair.route;
        asm volatile("" : "+r"(route) : : "memory");
        if (route != input[0]) continue;
        unsigned char* const row = RowStart(record);
        if (Header(record).rowLength == 0) continue;
        reply = InvalidateRow(pair, row);
    }
    return reply;
}

__attribute__((naked, noipa)) unsigned MessageBankCache::InvalidateRoute(unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&InvalidateRouteIncoming) : "memory");
}
} // namespace nfs::audio

NFS_BIND_CODE(0x00832c1d, nfs::audio::MessageBankCache::InvalidateRoute);
NFS_DIAGNOSTIC_CODE(0x00832c1d, nfs::audio::MessageBankCache::InvalidateRoute);
