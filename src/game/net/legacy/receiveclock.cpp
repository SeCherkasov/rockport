#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/net/sessions/online_manager_storage.h"
#include "game/time/clock.h"
#include "game/net/legacy/bitstreamrecord.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::time {
long double TickerDifference_45ce70(unsigned start, unsigned end);
}  // namespace nfs::time


// ReceiveClock, EA library unit 00.

namespace nfs::net {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace


// 0x0045CE40 bGetTicker: cdecl, no words.
// 0x0045CE70 bGetTickerDifference: cdecl, two words, answer in st(0).
using Span7920b0Fn = long double(unsigned start, unsigned end);
// 0x00735960: thiscall, `ret 0x10`.
using Clock7920b0Fn = void NFS_THISCALL(void* self, unsigned now,
                                        unsigned first, float span,
                                        unsigned third);

// 0x007920B0, 140 bytes. Takes the ticker, reads three 32-bit words from
// the stream; the second is kept, and the first is turned into the span
// from it to the ticker (0x0045CE70) times [0x00890D60], rounded (`fstp`
// at 0x0079210B). Hands ticker, second word, span and third word to
// 0x00735960 on 0x009B0FA0. Cdecl, bare `ret`.
void ReceiveClock_7920b0(void* stream) {
    const unsigned now = ::nfs::time::ReadTicker();
    unsigned first = 0u;
    ::nfs::net::BitStreamRecord::Read(stream, &first, 0x20u);
    unsigned second = 0u;
    ::nfs::net::BitStreamRecord::Read(stream, &second, 0x20u);
    volatile float slot =
        ::nfs::Named<Span7920b0Fn>(&::nfs::time::TickerDifference_45ce70)(first, now) *
        static_cast<long double>(Global<const float>(NFS_AT(earlySharedFloat0p001)));
    const float span = slot;
    unsigned third = 0u;
    ::nfs::net::BitStreamRecord::Read(stream, &third, 0x20u);
    ::nfs::CodeAt<Clock7920b0Fn>(0x00735960u)(
        reinterpret_cast<void*>(NFS_AT(onlineManagerStorage)), now, second, span, third);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007920b0, nfs::net::ReceiveClock_7920b0);
NFS_DIAGNOSTIC_CODE(0x007920b0, nfs::net::ReceiveClock_7920b0);
