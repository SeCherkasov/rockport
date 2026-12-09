#include "core/original_data/shared/text_tokens.h"
#include "game/net/parameters/time_parameter.h"
#include "game/string/formatting/formatter.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/parameters/parameter_lookup.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
int FormatDollarHex_83ffa0(char* destination, const unsigned* source);
unsigned PackVersion_83af60(const char* text, unsigned fallback);
}  // namespace nfs::net
namespace nfs::str {
int ParseInt(const char* text, int fallback);
}  // namespace nfs::str



// 0x00845290 -- read one session line into the 0x674-byte record it describes.
//
// The subsystem is `net`: the line is the `\name\value` text of the EA online
// protocol, read with the same four helpers as
// src/game/net/legacy/playerline.cpp, and the record is the block its four callers
// hand over -- two of them fresh from 0x0078AF00 with `push 0x674` right in
// front of the call, which is the size the opening fill clears.
//
// cdecl, two stack words, bare `ret`. Nothing is answered: what stays in eax
// is the last call's own, and none of the four callers looks at it.
//
// The record:
//   +0x0000  int        IDENT, and -1 when the line does not carry one
//   +0x0004  char[0x24] NAME
//   +0x0028  char[0x10] SELF
//   +0x0038  char[0x10] HOST
//   +0x0048  int        ROOM
//   +0x004C  char[0x80] SESS, or a name made up out of the first two players
//   +0x00CC  char[0x84] PARAMS
//   +0x0150  char[0x10] PLATPARAMS
//   +0x0160  int        CUSTFLAGS
//   +0x0164  int        SYSFLAGS
//   +0x0168  int        MINSIZE
//   +0x016C  int        MAXSIZE
//   +0x0170  int        SEED
//   +0x0174  unsigned   WHEN, a timestamp
//   +0x0178  char[0x40] AUTH
//   +0x01B8  int        NUMPART, how many of the parts below arrived
//   +0x01BC  part[2]    stride 0x28
//   +0x020C  int        COUNT, how many of the players below arrived
//   +0x0210  int        PRIV
//   +0x0214  player[8]  stride 0x8C
//
// A part:
//   +0x0000  int        PARTSIZE<n>
//   +0x0004  char[0x24] PARTPARAMS<n>
//
// A player:
//   +0x0000  int        OPID<n>
//   +0x0004  char[0x10] OPPO<n>
//   +0x0014  unsigned   ADDR<n>, a dotted quad folded into a word
//   +0x0018  unsigned   LADDR<n>, the same for the local address
//   +0x001C  char[0x40] MADDR<n>, and when the line does not carry one it is
//                       spelled out of ADDR<n> instead
//   +0x005C  int        OPPART<n>
//   +0x0060  int        OPFLAG<n>
//   +0x0064  int        PRES<n>
//   +0x0068  char[0x24] OPPARAM<n>
//
// Both counts are read again at the head of every turn, exactly as the
// original reads them (0x008456AF and 0x0084572E), rather than once before the
// loop: what the turn writes lies in the same record.
//
// The original wraps the body in a /GS stack cookie -- `mov eax,ds:0x906980`
// into the slot below the frame and `call 0x007D6CB0` before each return. We do
// not reproduce it, the same choice as src/game/net/rooms/roomrequests.cpp.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The field names are the game's own strings, not copies: the original hands
// over the address in .rdata, and a literal of ours would be another address
// for the same letters.
inline const char* Text(unsigned address) {
    const char* place = reinterpret_cast<const char*>(address);
    __asm__("" : "+r"(place));
    return place;
}

// 0x0083A670 -- cdecl, two stack words. Ours: ::nfs::net::ParameterLookup::Find.

// 0x0083B210 -- cdecl, four stack words. Ours: ::nfs::net::ParameterValueReader::Read.

// 0x0083ABC0 -- cdecl, two stack words. Ours: nfs::str::ParseInt_83abc0.
using ReadNumberFn = int(const char*, int);

// 0x0083AF60 -- cdecl, two stack words. Ours:
// nfs::net::PackVersion_83af60: a dotted quad folded into four bytes.
using PackQuadFn = unsigned(const char*, unsigned);

// 0x0083FFA0 -- cdecl, two stack words. Ours:
// nfs::net::FormatDollarHex_83ffa0: the "$%08x" spelling of one word read
// through a pointer.
using SpellAddressFn = int(char*, const unsigned*);

// 0x007C6100 -- cdecl, variadic: sprintf. Ours: nfs::::nfs::str::format::PrintfFormatter::PrintBuffer.

constexpr unsigned kWords = 0x19du;

constexpr unsigned kIdent = 0x0000u;
constexpr unsigned kName = 0x0004u;
constexpr unsigned kSelf = 0x0028u;
constexpr unsigned kHost = 0x0038u;
constexpr unsigned kRoom = 0x0048u;
constexpr unsigned kSession = 0x004cu;
constexpr unsigned kParams = 0x00ccu;
constexpr unsigned kPlatParams = 0x0150u;
constexpr unsigned kCustomFlags = 0x0160u;
constexpr unsigned kSystemFlags = 0x0164u;
constexpr unsigned kMinSize = 0x0168u;
constexpr unsigned kMaxSize = 0x016cu;
constexpr unsigned kSeed = 0x0170u;
constexpr unsigned kWhen = 0x0174u;
constexpr unsigned kAuth = 0x0178u;
constexpr unsigned kPartCount = 0x01b8u;
constexpr unsigned kParts = 0x01bcu;
constexpr unsigned kPlayerCount = 0x020cu;
constexpr unsigned kPrivate = 0x0210u;
constexpr unsigned kPlayers = 0x0214u;

constexpr unsigned kPartStride = 0x28u;
constexpr unsigned kPartSize = 0x00u;
constexpr unsigned kPartParams = 0x04u;

constexpr unsigned kPlayerStride = 0x8cu;
constexpr unsigned kPlayerIdent = 0x00u;
constexpr unsigned kPlayerName = 0x04u;
constexpr unsigned kPlayerAddress = 0x14u;
constexpr unsigned kPlayerLocalAddress = 0x18u;
constexpr unsigned kPlayerSpelled = 0x1cu;
constexpr unsigned kPlayerPart = 0x5cu;
constexpr unsigned kPlayerFlags = 0x60u;
constexpr unsigned kPlayerPresence = 0x64u;
constexpr unsigned kPlayerParams = 0x68u;

// The empty string the reader is handed as its separator.
constexpr auto kNoSeparator = NFS_DATA_LOCATION(sharedZeroSentinel);

// The name buffer is the frame slot the original keeps at [esp+0x14]: the
// longest name it ever spells there is PARTPARAMS<n>.
constexpr unsigned kNameBytes = 0x1cu;

}  // namespace

void ReadSessionLine_845290(void* record, const char* line) {
    ::nfs::ZeroWordsBlock(record, kWords);

    At<int>(record, kIdent) = ::nfs::Named<ReadNumberFn>(&::nfs::str::ParseInt)(
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(rdata_008B6EB0))), -1);

    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(nameFieldToken))),
        &At<char>(record, kName), 0x24, Text(NFS_LOCATION_ADDRESS(kNoSeparator)));

    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(rdata_008C6D94))),
        &At<char>(record, kSelf), 0x10, Text(NFS_LOCATION_ADDRESS(kNoSeparator)));

    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(rdata_008C681C))),
        &At<char>(record, kHost), 0x10, Text(NFS_LOCATION_ADDRESS(kNoSeparator)));

    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(rdata_008B6FA8))),
        &At<char>(record, kParams), 0x84, Text(NFS_LOCATION_ADDRESS(kNoSeparator)));

    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(rdata_008B7124))),
        &At<char>(record, kPlatParams), 0x10, Text(NFS_LOCATION_ADDRESS(kNoSeparator)));

    At<int>(record, kRoom) = ::nfs::Named<ReadNumberFn>(&::nfs::str::ParseInt)(
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(rdata_008C6D8C))), 0);

    At<int>(record, kCustomFlags) = ::nfs::Named<ReadNumberFn>(&::nfs::str::ParseInt)(
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(rdata_008B6F9C))), 0);

    At<int>(record, kSystemFlags) = ::nfs::Named<ReadNumberFn>(&::nfs::str::ParseInt)(
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(rdata_008B6E9C))), 0);

    At<int>(record, kPlayerCount) = ::nfs::Named<ReadNumberFn>(&::nfs::str::ParseInt)(
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(rdata_008B6EB8))), 0);

    At<int>(record, kPrivate) = ::nfs::Named<ReadNumberFn>(&::nfs::str::ParseInt)(
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(rdata_0089E98C))), 0);

    At<int>(record, kMinSize) = ::nfs::Named<ReadNumberFn>(&::nfs::str::ParseInt)(
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(rdata_008B6E88))), 0);

    At<int>(record, kMaxSize) = ::nfs::Named<ReadNumberFn>(&::nfs::str::ParseInt)(
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(rdata_008B6FE0))), 0);

    At<int>(record, kPartCount) = ::nfs::Named<ReadNumberFn>(&::nfs::str::ParseInt)(
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(rdata_008C6D84))), 0);

    At<int>(record, kSeed) = ::nfs::Named<ReadNumberFn>(&::nfs::str::ParseInt)(
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(rdata_008C6D7C))), 0);

    At<unsigned>(record, kWhen) = ::nfs::net::TimeParameter::ParseEpoch(
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(rdata_008B7084))), 0);

    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(rdata_008B708C))),
        &At<char>(record, kAuth), 0x40, Text(NFS_LOCATION_ADDRESS(kNoSeparator)));

    char name[kNameBytes];

    for (int index = 0; index < At<int>(record, kPlayerCount); ++index) {
        void* const player = &At<char>(
            record, kPlayers + static_cast<unsigned>(index) * kPlayerStride);

        ::nfs::str::format::PrintfFormatter::PrintBuffer(name, Text(NFS_AT(rdata_008C6D74)),
                                                 index);
        At<int>(player, kPlayerIdent) =
            ::nfs::Named<ReadNumberFn>(&::nfs::str::ParseInt)(
                ::nfs::net::ParameterLookup::Find(line, name), 0);

        ::nfs::str::format::PrintfFormatter::PrintBuffer(name, Text(NFS_AT(rdata_008B7040)),
                                                 index);
        ::nfs::net::ParameterValueReader::Read(
            ::nfs::net::ParameterLookup::Find(line, name),
            &At<char>(player, kPlayerName), 0x10, Text(NFS_LOCATION_ADDRESS(kNoSeparator)));

        ::nfs::str::format::PrintfFormatter::PrintBuffer(name, Text(NFS_AT(rdata_008C6D6C)),
                                                 index);
        At<unsigned>(player, kPlayerAddress) =
            ::nfs::Named<PackQuadFn>(&::nfs::net::PackVersion_83af60)(
                ::nfs::net::ParameterLookup::Find(line, name), 0u);

        ::nfs::str::format::PrintfFormatter::PrintBuffer(name, Text(NFS_AT(rdata_008C6D64)),
                                                 index);
        At<unsigned>(player, kPlayerLocalAddress) =
            ::nfs::Named<PackQuadFn>(&::nfs::net::PackVersion_83af60)(
                ::nfs::net::ParameterLookup::Find(line, name), 0u);

        ::nfs::str::format::PrintfFormatter::PrintBuffer(name, Text(NFS_AT(rdata_008C6D5C)),
                                                 index);
        ::nfs::net::ParameterValueReader::Read(
            ::nfs::net::ParameterLookup::Find(line, name),
            &At<char>(player, kPlayerSpelled), 0x40, Text(NFS_LOCATION_ADDRESS(kNoSeparator)));

        // The word is put in a slot of its own because the spelling reads it
        // through a pointer. The original spends its own second argument slot
        // on that (0x008455DB); a local of ours is the same thing said in C.
        const unsigned packed = At<unsigned>(player, kPlayerAddress);
        if (At<char>(player, kPlayerSpelled) == 0 && packed != 0u) {
            ::nfs::Named<SpellAddressFn>(&::nfs::net::FormatDollarHex_83ffa0)(
                &At<char>(player, kPlayerSpelled), &packed);
        }

        ::nfs::str::format::PrintfFormatter::PrintBuffer(name, Text(NFS_AT(rdata_008C6D50)),
                                                 index);
        At<int>(player, kPlayerPart) =
            ::nfs::Named<ReadNumberFn>(&::nfs::str::ParseInt)(
                ::nfs::net::ParameterLookup::Find(line, name), 0);

        ::nfs::str::format::PrintfFormatter::PrintBuffer(name, Text(NFS_AT(rdata_008C6D44)),
                                                 index);
        ::nfs::net::ParameterValueReader::Read(
            ::nfs::net::ParameterLookup::Find(line, name),
            &At<char>(player, kPlayerParams), 0x24, Text(NFS_LOCATION_ADDRESS(kNoSeparator)));

        ::nfs::str::format::PrintfFormatter::PrintBuffer(name, Text(NFS_AT(rdata_008C6D38)),
                                                 index);
        At<int>(player, kPlayerFlags) =
            ::nfs::Named<ReadNumberFn>(&::nfs::str::ParseInt)(
                ::nfs::net::ParameterLookup::Find(line, name), 0);

        ::nfs::str::format::PrintfFormatter::PrintBuffer(name, Text(NFS_AT(rdata_008C6D30)),
                                                 index);
        At<int>(player, kPlayerPresence) =
            ::nfs::Named<ReadNumberFn>(&::nfs::str::ParseInt)(
                ::nfs::net::ParameterLookup::Find(line, name), 0);
    }

    for (int index = 0; index < At<int>(record, kPartCount); ++index) {
        void* const part = &At<char>(
            record, kParts + static_cast<unsigned>(index) * kPartStride);

        ::nfs::str::format::PrintfFormatter::PrintBuffer(name, Text(NFS_AT(rdata_008C6D24)),
                                                 index);
        At<int>(part, kPartSize) = ::nfs::Named<ReadNumberFn>(&::nfs::str::ParseInt)(
            ::nfs::net::ParameterLookup::Find(line, name), 0);

        ::nfs::str::format::PrintfFormatter::PrintBuffer(name, Text(NFS_AT(rdata_008C6D14)),
                                                 index);
        ::nfs::net::ParameterValueReader::Read(
            ::nfs::net::ParameterLookup::Find(line, name),
            &At<char>(part, kPartParams), 0x24, Text(NFS_LOCATION_ADDRESS(kNoSeparator)));
    }

    // SESS, when the line carries it. When it does not, the name is made out
    // of the first two players and the timestamp instead -- which is why the
    // two players are read before this and not after.
    const char* const carried =
        ::nfs::net::ParameterLookup::Find(line, Text(NFS_AT(rdata_008B7130)));
    if (carried != nullptr) {
        ::nfs::net::ParameterValueReader::Read(carried,
                                               &At<char>(record, kSession),
                                               0x80, Text(NFS_LOCATION_ADDRESS(kNoSeparator)));
        return;
    }

    ::nfs::str::format::PrintfFormatter::PrintBuffer(
        &At<char>(record, kSession), Text(NFS_AT(rdata_008C6D08)),
        &At<char>(record, kPlayers + kPlayerName),
        &At<char>(record, kPlayers + kPlayerStride + kPlayerName),
        At<unsigned>(record, kWhen));
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00845290, nfs::net::ReadSessionLine_845290);
NFS_DIAGNOSTIC_CODE(0x00845290, nfs::net::ReadSessionLine_845290);
