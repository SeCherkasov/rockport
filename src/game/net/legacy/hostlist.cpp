#include "game/video/subtitles/subtitle_shared_text.h"
#include "game/net/sessions/channel_record_table.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/parameters/parameter_lookup.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net
namespace nfs::sweep49 {
void Update_8450a0(void* session, int key, int value, int extra);
}  // namespace nfs::sweep49



// One body: 0x00853550, the reader of the two numeric fields a host record
// carries -- "Z" at 0x008C6F14 and "G" at 0x008C2748.
//
// Both fields are text and both are read through the same pair: 0x0083A670
// finds the field in the record and 0x0083B210 copies it into a buffer with a
// default, the default here being the empty string at 0x00890978. What comes
// back is a run of numbers with a separator between them, and the body walks
// the two runs side by side, taking two numbers from the first and one from the
// second and handing the three to 0x008450A0.
//
// The original wraps the body in a /GS stack cookie -- `mov eax,ds:0x906980`
// into the slot below the frame and `call 0x007D6CB0` before the return. We do
// not reproduce it: the module has no __security_check_cookie of its own and
// the check is not part of what the function computes, the same choice as
// src/game/net/legacy/servicestart.cpp and src/game/net/legacy/address.cpp.

//
// A note on the calls below. Where the address is one the module has already
// replaced -- and most of the helpers this file reaches are -- the call is
// written `CodeAt` and not `OriginalAt`: the two differ only in what they
// assert, and `make abi` refuses OriginalAt on an address we have replaced,
// because such a call reaches our own body rather than the game's. The
// remaining OriginalAt calls are the addresses nothing in the tree stands on.

namespace nfs::net {
namespace {

// 0x00844A30 -- cdecl, two stack words, plain `ret`: entry `index` of the table
// at owner+0x1834, or null when there is no table. Used here only as the guard
// that says the owner has one at all.

// 0x0083A670 -- cdecl, two stack words, plain `ret`: find the named field in
// the record and answer its text, or null.

// 0x0083B210 -- cdecl, four stack words, plain `ret`: copy the text into the
// buffer, at most `size` bytes, putting `fallback` there when the text is null.

// 0x008450A0 -- cdecl, four stack words, plain `ret`: hand one triple to the
// owner's table.
using PublishFn = void(void* owner, int first, int second, int third);

constexpr auto kPrimaryKey = NFS_DATA_LOCATION(rdata_008C6F0C, 0x8);    // "Z"
constexpr auto kSecondaryKey = [] { return reinterpret_cast<unsigned>(::nfs::video::RoomFieldG()); };  // "G"
constexpr auto kEmpty = NFS_DATA_LOCATION(sharedZeroSentinel);         // ""
constexpr unsigned kPrimaryBytes = 0x300u;
constexpr unsigned kSecondaryBytes = 0x180u;

}  // namespace

// 0x00853550. cdecl, two stack words, plain `ret`, no answer.
//
// Nothing happens for an owner with no table: 0x00844A30 asked for entry zero
// answers null and the body returns, and so it does for a "Z" field that came
// back empty.
//
// Each turn of the loop reads three numbers.
//
// The first is read digit by digit off the "Z" buffer, and the two ways it can
// end the whole loop are different: a character below '0' where a number was
// expected ends it, and so does a number that came out zero. Everything between
// the numbers is a separator and exactly one byte of it is stepped over -- the
// original tests for the terminator before stepping, so the walk cannot run off
// the end of the buffer even when the text is malformed.
//
// The second is read the same way off the same buffer, with one difference that
// matters: it is allowed to be absent. A character that is not a digit leaves it
// zero and the walk carries on.
//
// The third comes off the "G" buffer, and its loop carries a quirk of the
// original that is reproduced here on purpose. The guard on the high end is
// `cmp BYTE PTR [esi],0x39` at 0x00853654 -- it reads the *other* cursor, the
// one walking the "Z" buffer, and not the digit it has just loaded. The low
// guard is on the right character. So the third number stops on whatever the
// first buffer happens to be pointing at, and that is what the game does; it is
// not a transcription slip.
//
// The turn ends by handing the three to 0x008450A0 and looking at the "Z"
// cursor: a terminator there ends the loop, anything else starts another turn.
void ApplyFieldTriples_853550(void* owner, void* record) {
    if (::nfs::net::ChannelRecordTable::KeyTable(owner, 0) == nullptr) {
        return;
    }

    char primary[kPrimaryBytes];
    char secondary[kSecondaryBytes];

    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(
            reinterpret_cast<const char*>(record), reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kPrimaryKey))),
        primary, static_cast<int>(kPrimaryBytes),
        reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kEmpty)));

    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(
            reinterpret_cast<const char*>(record), reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kSecondaryKey))),
        secondary, static_cast<int>(kSecondaryBytes),
        reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kEmpty)));

    if (primary[0] == '\0') {
        return;
    }

    const char* run = primary;
    const char* tail = secondary;

    for (;;) {
        // The first number. The comparisons are signed byte comparisons in the
        // original (`cmp al,0x30; jl`), so a byte above 0x7F counts as below
        // '0' and ends the walk.
        signed char digit = static_cast<signed char>(*run);
        if (digit < '0') {
            return;
        }
        int first = 0;
        while (digit <= '9') {
            first = first * 10 + (digit & 0xf);
            ++run;
            digit = static_cast<signed char>(*run);
            if (digit < '0') {
                break;
            }
        }
        if (first == 0) {
            return;
        }
        if (*run != '\0') {
            ++run;
        }

        // The second number, off the same buffer and allowed to be absent.
        int second = 0;
        digit = static_cast<signed char>(*run);
        while (digit >= '0' && digit <= '9') {
            second = second * 10 + (digit & 0xf);
            ++run;
            digit = static_cast<signed char>(*run);
        }
        if (*run != '\0') {
            ++run;
        }

        // The third, off the other buffer, with the original's own guard.
        int third = 0;
        signed char other = static_cast<signed char>(*tail);
        if (other != '\0') {
            for (;;) {
                if (other < '0' ||
                    static_cast<signed char>(*run) > '9') {
                    if (*tail != '\0') {
                        ++tail;
                    }
                    break;
                }
                third = third * 10 + (other & 0xf);
                ++tail;
                other = static_cast<signed char>(*tail);
                if (other == '\0') {
                    break;
                }
            }
        }

        ::nfs::Named<PublishFn>(&::nfs::sweep49::Update_8450a0)(owner, first, second, third);
        if (*run == '\0') {
            return;
        }
    }
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00853550, nfs::net::ApplyFieldTriples_853550);
NFS_DIAGNOSTIC_CODE(0x00853550, nfs::net::ApplyFieldTriples_853550);
