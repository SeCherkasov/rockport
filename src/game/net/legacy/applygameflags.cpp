#include "core/original_data/shared/online_mixed_operands.h"
#include "core/opaque.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/net/sessions/sessionrecords.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net
namespace nfs::str {
int ParseInt(const char* text, int fallback);
}  // namespace nfs::str



// 0x0079B3A0 -- spread the session's flag word, and three of its text fields,
// into the settings block the rest of the game reads.
//
// thiscall, no stack arguments, plain `ret`. The block is 0x134 bytes into
// whatever the pointer at 0x0091CF90 names; the flag word is at +0x28 of the
// session and is read afresh for every field, exactly as the original reads it
// afresh -- eight separate loads, not one.
//
// Three of the writes are chains rather than bits, and the shape of each one
// matters:
//
//   +0x34   the sign bit wins, then 0x40000000, then 0x20000000; when none of
//           the three is set the field is left as it was. That is a fall-out,
//           not a default -- there is no store on that path at all.
//   +0x2C   0x100000 through 0x1000000 in order, one value each; the tail is
//           `and; neg; sbb; add 6`, which is 5 when 0x2000000 is set and 6
//           when it is not. So this chain always stores.
//
// The three text lookups go through a pair the original runs off one shared
// push: 0x0083A670 finds the value for a key in the text at +0xAC of the
// session, and 0x0083ABC0 turns it into a number. MSVC pushed the zero that is
// the second argument of the second call before the first call and let the
// first call read past it -- the same trick it uses for 0x00794F80 and
// 0x00793340 elsewhere in this band. Two of the three answers are kept as a
// byte and one as a word.
//
// The tail is guarded on the singleton 0x0079CA30 answers with: when its word
// at +0x08 is not -1 there is nothing to do. Otherwise the session's name at
// +0x44 is split on the first '.', and what follows the dot is handed back to
// the singleton through 0x0079B260. The `test eax,eax` between the two tests
// is on the singleton's address plus eight and can only fail for an address of
// -8; it is written out because the original writes it.

namespace nfs::net {
namespace {

SessionRecordPrefix& Session(void* base) {
    return *reinterpret_cast<SessionRecordPrefix*>(static_cast<unsigned char*>(base) + 0x1c);
}

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x0083A670 -- cdecl, two arguments; finds a key's value in a text.
// 0x0083ABC0 -- cdecl, two arguments; reads that value as a number.
using ToNumberFn = int(const char* value, int fallback);
// 0x0079CA30 -- cdecl, no arguments; the lazily built session singleton.
// 0x0079B260 -- thiscall, four stack arguments, `ret 0x10`.
// 0x00460F20 -- bStrChr, cdecl, two arguments.
using StrChrFn = char*(const char* text, int character);

int FieldNumber(void* self, unsigned key) {
    const char* const value = ::nfs::net::ParameterLookup::Find(
        &Session(self).field_90,
        reinterpret_cast<const char*>(key));
    return ::nfs::Named<ToNumberFn>(&::nfs::str::ParseInt)(value, 0);
}

}  // namespace

void NFS_THISCALL ApplyGameFlags_79b3a0(void* self) {
    unsigned char* const block =
        static_cast<unsigned char*>(NFS_OBJ(bss_0091CF90, .field_00)) + 0x134;

    At<unsigned char>(block, 0x0d) =
        static_cast<unsigned char>((Session(self).field_0c >> 9) & 1u);
    At<unsigned char>(block, 0x0f) =
        static_cast<unsigned char>((Session(self).field_0c >> 10) & 1u);
    At<unsigned char>(block, 0x0e) =
        static_cast<unsigned char>((Session(self).field_0c >> 11) & 1u);
    At<unsigned char>(block, 0x2b) =
        static_cast<unsigned char>((Session(self).field_0c >> 13) & 1u);
    At<unsigned char>(block, 0x44) =
        static_cast<unsigned char>((Session(self).field_0c >> 14) & 1u);

    {
        const unsigned flags = Session(self).field_0c;
        if ((flags & 0x80000000u) != 0u) {
            At<int>(block, 0x34) = 1;
        } else if ((flags & 0x40000000u) != 0u) {
            At<int>(block, 0x34) = 0;
        } else if ((flags & 0x20000000u) != 0u) {
            At<int>(block, 0x34) = 2;
        }
    }

    At<int>(block, 0x58) = FieldNumber(self, NFS_AT(onlineEventKey));
    At<unsigned char>(block, 0x5c) =
        static_cast<unsigned char>(FieldNumber(self, NFS_AT(onlineLapCountKey)));
    At<unsigned char>(block, 0x5d) =
        static_cast<unsigned char>((Session(self).field_0c >> 12) & 1u);
    At<unsigned char>(block, 0x04) =
        static_cast<unsigned char>(FieldNumber(self, NFS_AT(onlineMSettingKey)));

    {
        const unsigned flags = Session(self).field_0c;
        if ((flags & 0x00100000u) != 0u) {
            At<int>(block, 0x2c) = 0;
        } else if ((flags & 0x00200000u) != 0u) {
            At<int>(block, 0x2c) = 1;
        } else if ((flags & 0x00400000u) != 0u) {
            At<int>(block, 0x2c) = 2;
        } else if ((flags & 0x00800000u) != 0u) {
            At<int>(block, 0x2c) = 3;
        } else if ((flags & 0x01000000u) != 0u) {
            At<int>(block, 0x2c) = 4;
        } else {
            At<int>(block, 0x2c) = (flags & 0x02000000u) != 0u ? 5 : 6;
        }
    }

    auto* const probe = ::nfs::Opaque(&RosterOwnerPrefix::Instance()->member_08);
    if (SessionSignedWord(probe->field_00) != -1 && probe != nullptr) {
        return;
    }

    char* const dot = ::nfs::CodeAt<StrChrFn>(0x00460f20u)(
        &Session(self).field_28,
        '.');
    if (dot == nullptr) {
        return;
    }
    ::nfs::net::RosterOwnerPrefix::RequestJoinRoom(
        ::nfs::net::RosterOwnerPrefix::Instance(), dot + 1, nullptr, 0u, 0u);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0079b3a0, nfs::net::ApplyGameFlags_79b3a0);
NFS_DIAGNOSTIC_CODE(0x0079b3a0, nfs::net::ApplyGameFlags_79b3a0);
