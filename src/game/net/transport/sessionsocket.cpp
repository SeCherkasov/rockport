#include "game/audio/state/audio_clock_state.h"
#include "game/audio/registry/audio_group_registry_slots.h"
#include "game/net/sessions/datagram_session_control.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net



// OpenSessionSocket, PlaceMomentInSpan, EA library unit 26.

// Batch 15, fourteenth file.

namespace nfs::net {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    T* place = reinterpret_cast<T*>(address);
    __asm__("" : "+r"(place));
    return *place;
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x0082FB80 -- place a moment inside one span of a stream and answer which
// part of that span it falls in.
//
// cdecl, bare `ret`, four stack arguments; the answer is read by the caller.
// Both a negative span number and a record whose bit 15 at +0x08 is set are
// refused with 1 -- the same field is read as a whole word further down, so it
// is read here as one word too and the sign asked of bit 15, rather than
// through a second type over the same four bytes.
//
// The stream lives under the root at 0x009C2964: +0x18 is its header, +0x1C
// the order of its spans, +0x3C its samples. A span past the count at +0x12 of
// the header has no entry at all, and the original walks into the null it left
// in the register; that is kept, because no caller reaches it.
//
// The rate of the span is the second word of its sample, read unsigned, and it
// is divided by the product of two fields of the entry when the entry names
// them -- that is the entry's own subdivision. When the entry's bit 0 at +0x0C
// is set the rate is not the span's at all but the clock's own, at +0x04.
//
// Everything below is measured against that rate on the x87 stack, and the
// stack is what the arithmetic here is written in: `long double` on i386 is
// that stack, so the two conversions the original makes -- extended for the
// division, truncated toward zero by `_ftol` -- happen in the same two places.
// The reciprocal is dropped after the first two answers, and the two forms
// that need to go back the other way multiply by the rate itself.
//
// The kind is the top two bits of the record's +0x08:
//   1  answer the offset inside the subdivision, counting from one
//   2  answer the remainder of the clock over the first measure, and the
//      distance left to the end of the subdivision
//   3  the moment lands on a boundary; the answer is one
//   0  nothing is known and the answer is -1
//
// Whatever is written out is finally shifted by the stream's own origin at
// 0x009C2980, unless it came out zero.
int PlaceMomentInSpan_82fb80(int span, void* record, void* clock, int* out) {
    if ((At<unsigned>(record, 8) & 0x8000u) != 0 || span < 0) {
        return 1;
    }

    void* const root = Global<void*>(::nfs::audio::ActiveBankAddress());
    unsigned char* const header = At<unsigned char*>(root, 0x18);
    const int spans = At<unsigned short>(header, 0x12);

    unsigned char* entry;
    if (span > spans) {
        entry = nullptr;
    } else {
        unsigned short* const order = At<unsigned short*>(root, 0x1c);
        entry = header + order[span] * 4;
    }
    __asm__("" : "+r"(entry));

    const int slot = At<short>(entry, 0);
    unsigned char* const samples = At<unsigned char*>(root, 0x3c);
    const int step = *reinterpret_cast<int*>(samples + slot * 8 - 4);
    const bool fromClock = (entry[0x0c] & 1) != 0;

    long double rate = static_cast<long double>(static_cast<unsigned>(step));

    const unsigned shape = At<unsigned>(entry, 4);
    if ((shape & 0xf00000u) != 0) {
        const unsigned parts = ((shape >> 0x14) & 0xf) * entry[7];
        rate = rate / static_cast<long double>(parts);
    }

    if (fromClock) {
        rate = static_cast<long double>(static_cast<unsigned>(At<int>(clock, 4)));
    }

    const int origin = At<int>(clock, 0x18);
    const int reach = At<int>(clock, 0x0c) - origin;

    const long double scale =
        static_cast<long double>(Global<float>(NFS_AT(sharedUnitAndBaseInterface))) / rate;

    const int measured =
        static_cast<int>(static_cast<long double>(static_cast<unsigned>(origin)) * scale);
    const int stretched =
        static_cast<int>(static_cast<long double>(reach) * scale);

    int answer = -1;
    switch ((At<unsigned>(record, 8) >> 0x1c) & 3u) {
        case 1: {
            const int walked = stretched + 1;
            const int reached =
                static_cast<int>(static_cast<long double>(walked) * rate) - reach;
            *out = reached;
            const unsigned parts = (At<unsigned>(entry, 4) >> 0x14) & 0xfu;
            answer = static_cast<int>(static_cast<unsigned>(walked) % parts) + 1;
            break;
        }
        case 2: {
            const int over =
                static_cast<int>(static_cast<long double>(measured) * rate);
            *out = static_cast<int>(static_cast<unsigned>(At<int>(clock, 0x18)) %
                                    static_cast<unsigned>(over));
            const unsigned parts = (At<unsigned>(entry, 4) >> 0x14) & 0xfu;
            answer = static_cast<int>(
                         parts - static_cast<unsigned>(measured) % parts) + 1;
            break;
        }
        case 3: {
            const int walked = stretched + 1;
            *out = static_cast<int>(static_cast<long double>(walked) * rate) - reach;
            answer = 1;
            break;
        }
        default:
            break;
    }

    if (*out != 0) {
        *out = *out + static_cast<int>(::nfs::audio::AudioGroupTimestamp());
    }
    return answer;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0082fb80, nfs::net::PlaceMomentInSpan_82fb80);
NFS_DIAGNOSTIC_CODE(0x0082fb80, nfs::net::PlaceMomentInSpan_82fb80);
