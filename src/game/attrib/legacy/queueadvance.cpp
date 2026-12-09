#include "game/time/published_clock_ticks.h"
#include "game/audio/speech/scheduled_speech_event.h"
#include "game/memory/byte_memory.h"
#include "game/attrib/legacy/speech_speechhashidmap.h"
#include "game/attrib/instances/attrib.h"

#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// 0x00711950, 562 bytes, cdecl, bare `ret`, and no arguments at all: nothing
// past [esp_entry] is read on any of its five exits. One caller: 0x00716E30.
// The answer is `eax`: nought at four of the exits and the record itself at
// 0x00711B73.
//
// It works on one vector of record pointers -- 0x009933C0 its first element
// and 0x009933C4 one past its last -- and it does three things to it: it puts
// the tail in order, it walks it, and it may take one element out.
//
// The ordering (0x00711993..0x007119CE) is worth writing out carefully,
// because the loop MSVC left is not the `find_if` it reads like. `mov
// esi,[eax]` and `mov dl,[esi+0x3b]` both sit ABOVE the loop head at
// 0x007119A0 -- the two `mov edi,edi` bytes at 0x0071199E are the padding
// MSVC puts before a loop head, and the back edge at 0x007119AA is `75 f4`,
// which lands on 0x007119A0 and not on the load. So the byte tested is the
// first element's, once, and the walk either stops where it started or runs
// to the end without ever looking at another record. Both outcomes are kept
// here as they are: the first leads into the sort at 0x0070FC90 over
// [pivot, end) with 0x004B1D20 as the comparator, the second (0x007119AC)
// skips the sort entirely.
//
// The walk from 0x007119E0 takes each record in turn:
//
//   A record whose +0x39 byte is already set goes straight to the step at
//   0x00711AAA.
//
//   Otherwise the seven slots at +0x1C are counted -- a slot counts when it
//   is there and its own +0x04 byte is set -- and the count is compared
//   against the byte at +0x38. The original compares them sixteen bits wide
//   (`cmp bp,ax` at 0x00711A0E); the count cannot pass seven, so the width
//   changes nothing, and it is written out as the equality it is.
//
//     They agree: +0x39 goes to one, and unless bit 1 of +0x3E is set the
//     pointer at 0x00925AE8 is put at +0x10.
//
//     They do not: 0x0070C600 is run with 1. A +0x38 byte of nought -- re-read
//     after the call, as the original does -- or an answer of 2 takes the
//     record out of the vector. Otherwise the record's +0x08 key is looked up
//     in 0x009933F0 by SpeechHashIDMap::Lookup, a handle is bound
//     to what comes back by
//     nfs::attrib::HandleBindByKey<Lookup_4b8880>, and the `interrupt`
//     attribute (0xAECBB4AD, data/hash_names.txt; one byte, falling back on
//     DefaultValuePtr(1)) decides: set, and the body releases the handle and
//     answers nought.
//
//   Then, and on both paths, +0x39 is read again: still nought, and the body
//   answers nought. Set, and 0x0070C600 is run with -1, and its answer is
//   what the walk turns on -- 2 takes the record out, 4 steps the cursor on,
//   nought answers the record, and anything else leaves the cursor where it
//   is and goes round again.
//
// Taking a record out is written twice in the original (0x00711B0B and
// 0x00711B1F) and differs only in the register the length rides in; it is one
// thing here. The length is the original's `sub`/`sar 2`/`shl 2` round trip,
// kept as it stands rather than shortened to a subtraction, and the move is
// ::nfs::memory::Copy because that is the address the original calls.
//
// The MSVC exception frame and the state word it keeps at E-4 are not
// reproduced -- the module is built -fno-exceptions.


namespace nfs::audio {
void ReleaseFromGlobal_4b1ce0(void* block);
}  // namespace nfs::audio

namespace nfs::attrib {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x0070C600 -- cdecl over two words, bare `ret`, and its answer is the small
// number the walk turns on. Not ours.
using StepFn = int(void* record, int direction);

// 0x004B8880 -- nfs::attrib::HandleBindByKey<Lookup_4b8880>. Thiscall, three
// stack words, `ret 0xc`. Ours, and a template instantiation, hence CodeAt.

constexpr auto kFirst = NFS_DATA_LOCATION(bss_009933BC, 0x4);
constexpr auto kLast = NFS_DATA_LOCATION(bss_009933BC, 0x8);
constexpr auto kFallbackOwner = NFS_DATA_LOCATION(publishedWorldClockTicks);
constexpr unsigned kInterrupt = 0xaecbb4adu;  // `interrupt`

// The comparator 0x007119B2 pushes; the sort takes it as its fourth word.
using PredFn = unsigned char(unsigned, unsigned);
constexpr unsigned kLess = 0x004b1d20u;

// 0x0070FC90 is the sort itself: cdecl, four stack words, `add esp,0x10` at
// 0x007119CE. It is ours -- nfs::stl::SortPred<0x0070bab0, 0x0070c0b0,
// 0x0070f020> in stl/sortpred.cpp -- and it is a template over the three
// addresses each copy calls, so it cannot be named from here at all: an
// instantiation cannot be declared in another translation unit. The call goes
// by address, and the word for an address that is already ours is CodeAt.
using SortFn = void(unsigned* first, unsigned* last, int ideal, PredFn* less);
constexpr unsigned kSort = 0x0070fc90u;

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using ReleaseFromGlobal_4b1ce0Fn = decltype(
    ::nfs::audio::ReleaseFromGlobal_4b1ce0);

// 0x00711B0B and 0x00711B1F, which are the same thing written twice.
void DropAt(void** cursor, void* record) {
    unsigned char* const next = reinterpret_cast<unsigned char*>(cursor + 1);
    unsigned char* const last =
        reinterpret_cast<unsigned char*>(Global<void**>(NFS_LOCATION_ADDRESS(kLast)));
    const unsigned count =
        static_cast<unsigned>((last - next) >> 2) * 4u;
    ::nfs::memory::Copy(cursor, next, count);
    Global<void**>(NFS_LOCATION_ADDRESS(kLast)) = Global<void**>(NFS_LOCATION_ADDRESS(kLast)) - 1;
    ::nfs::audio::ScheduledSpeechEvent::ReleaseAndUnregister(record);
    ::nfs::Named<ReleaseFromGlobal_4b1ce0Fn>(&::nfs::audio::ReleaseFromGlobal_4b1ce0)(record);
}

}  // namespace

void* AdvanceQueue_711950() {
    void** cursor = Global<void**>(NFS_LOCATION_ADDRESS(kFirst));
    if (cursor == nullptr) {
        return nullptr;
    }
    void** last = Global<void**>(NFS_LOCATION_ADDRESS(kLast));

    const int length = static_cast<int>(last - cursor);
    if (length == 0) {
        return nullptr;
    }
    if (static_cast<unsigned>(length) > 1u) {
        void** pivot = cursor;
        void* const leader = *pivot;
        const unsigned char rank = At<unsigned char>(leader, 0x3b);
        bool ordered = true;
        while (rank > 0x64u) {
            ++pivot;
            if (pivot == last) {
                ordered = false;
                break;
            }
        }
        if (ordered) {
            ::nfs::CodeAt<SortFn>(kSort)(
                reinterpret_cast<unsigned*>(pivot),
                reinterpret_cast<unsigned*>(last),
                static_cast<int>(last - pivot),
                CodeAddress<PredFn*>(kLess));
            last = Global<void**>(NFS_LOCATION_ADDRESS(kLast));
            cursor = Global<void**>(NFS_LOCATION_ADDRESS(kFirst));
        }
    }

    while (cursor != last) {
        void* const record = *cursor;

        if (At<unsigned char>(record, 0x39) == 0) {
            unsigned ready = 0;
            for (unsigned slot = 0; slot < 7u; ++slot) {
                void* const child = At<void*>(record, 0x1c + slot * 4u);
                if (child != nullptr && At<unsigned char>(child, 0x04) != 0) {
                    ++ready;
                }
            }

            if (ready == At<unsigned char>(record, 0x38)) {
                At<unsigned char>(record, 0x39) = 1;
                if ((At<unsigned char>(record, 0x3e) & 0x02u) == 0) {
                    At<void*>(record, 0x10) = Global<void*>(NFS_LOCATION_ADDRESS(kFallbackOwner));
                }
            } else {
                const int stepped =
                    ::nfs::CodeAt<StepFn>(0x0070c600u)(record, 1);
                if (At<unsigned char>(record, 0x38) == 0 || stepped == 2) {
                    DropAt(cursor, record);
                    return nullptr;
                }

                const unsigned collectionKey = SpeechHashIDMap::Lookup(At<unsigned>(record, 0x08));
                CollectionHandle handle;
                CollectionHandle::BindSpeech(&handle, collectionKey);

                void* flag = handle.ValuePointer(kInterrupt, 0);
                if (flag == nullptr) {
                    flag = DefaultValuePtr(1);
                }
                const bool interrupted =
                    *static_cast<unsigned char*>(flag) != 0;
                HandleRelease(&handle);
                if (interrupted) {
                    return nullptr;
                }
            }
        }

        if (At<unsigned char>(record, 0x39) == 0) {
            return nullptr;
        }

        const int answer = ::nfs::CodeAt<StepFn>(0x0070c600u)(record, -1);
        if (answer == 2) {
            DropAt(cursor, record);
            return nullptr;
        }

        last = Global<void**>(NFS_LOCATION_ADDRESS(kLast));
        if (answer == 4) {
            if (cursor == last) {
                return nullptr;
            }
            ++cursor;
        } else if (answer == 0) {
            return record;
        }
    }

    return nullptr;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00711950, nfs::attrib::AdvanceQueue_711950);
NFS_DIAGNOSTIC_CODE(0x00711950, nfs::attrib::AdvanceQueue_711950);
