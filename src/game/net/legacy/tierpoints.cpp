#include "game/string/string.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/net/sessions/tier_point_table.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net
namespace nfs::str {
int ToLong(const char* text);
}  // namespace nfs::str



// 0x00795290, 324 bytes. cdecl -- bare `ret` at 0x007952CE and 0x007953D3 --
// and no arguments: nothing above the saved frame pointer is read.
//
// It reads three lists of ten numbers out of the session's 'conf' block and
// lays them into the table at 0x009B3E20, forty bytes per list:
//
//   list 0  'CIRCUIT_TIER_POINTS'  0x009B3E20
//   list 1  'SPRINT_TIER_POINTS'   0x009B3E48
//   list 2  'DRAG_TIER_POINTS'     0x009B3E70
//
// The session comes from 0x00794F80 and the block is its +0x38 read under the
// tag 'conf'; a missing session or a missing block answers -1 and writes
// nothing.
//
// Each list is one string of comma-separated numbers. It is read into a buffer
// of 0x60 bytes and then cut apart in place: the walk stops at the first comma
// or at the end, the stop is turned into a terminator, and what stands in
// front of it goes through bStrToLong. Exactly ten numbers are taken however
// short the string is -- a string that runs out keeps handing the terminator
// to bStrToLong, which answers 0 -- and a list whose text is empty leaves its
// ten entries as they stand.
//
// The key is spelled into a buffer of its own through bSPrintf, which is what
// the original does even though none of the three names carries a conversion.

namespace nfs::net {
namespace detail {
alignas(32) constinit TierPointTable sessionTierPoints{};
}  // namespace detail

namespace {

// The game's own strings, not copies of them.
const char* Text(unsigned address) {
    const char* place = reinterpret_cast<const char*>(address);
    __asm__("" : "+r"(place));
    return place;
}

// 0x00794F80, cdecl and no arguments.
// 0x00840C60, cdecl: the block and the tag it is asked for.
using BlockFn = const char*(void* holder, unsigned tag);
// 0x004647C0 bSPrintf, 0x00460C50 bStrLen, 0x00460F80 bStrToLong.
using PrintFn = int(char* into, const char* format);
using ToLongFn = int(const char* text);
// 0x0083A670 FindNamedValue and 0x0083B210 ReadText.

constexpr auto kFallback = NFS_DATA_LOCATION(sharedZeroSentinel);

}  // namespace

int LoadTierPoints_795290() {
    void* const session = ::nfs::net::LobbyCore::Global();
    void* const holder =
        *reinterpret_cast<void**>(static_cast<unsigned char*>(session) + 0x38);
    if (holder == nullptr) {
        return -1;
    }
    const char* const block =
        ::nfs::CodeAt<BlockFn>(0x00840c60u)(holder, 0x636f6e66u);
    if (block == nullptr) {
        return -1;
    }

    for (int list = 0; list < TierPointTable::kListCount; ++list) {
        char key[0x20];
        key[0] = '\0';
        // The original clears the remaining 0x1F bytes with seven words, a
        // half word and a byte; the block form spells the same fill.
        ::nfs::FillBlock(key + 1, 0u, 0x1fu);

        if (list == 0) {
            ::nfs::CodeAt<PrintFn>(0x004647c0u)(key, Text(NFS_AT(rdata_008B6E50)));
        } else if (list == 1) {
            ::nfs::CodeAt<PrintFn>(0x004647c0u)(key, Text(NFS_AT(rdata_008B6E3C)));
        } else if (list == 2) {
            ::nfs::CodeAt<PrintFn>(0x004647c0u)(key, Text(NFS_AT(rdata_008B6E28)));
        }

        char value[0x60];
        value[0] = '\0';
        ::nfs::FillBlock(value + 1, 0u, 0x5fu);
        ::nfs::net::ParameterValueReader::Read(
            ::nfs::net::ParameterLookup::Find(block, key),
            value,
            static_cast<int>(0x60u),
            static_cast<const char*>(reinterpret_cast<const void*>(NFS_LOCATION_ADDRESS(kFallback))));
        if (static_cast<int>(::nfs::str::Length(value)) == 0) {
            continue;
        }

        // base + list * ten words: the barrier keeps the three bases out of
        // the literals, the image names only the first.
        int* entry = ::nfs::Opaque(SessionTierPoints().entries) +
                     list * TierPointTable::kEntriesPerList;
        char* start = value;
        for (int taken = 0; taken < TierPointTable::kEntriesPerList; ++taken) {
            char* cursor = ::nfs::Opaque(start);
            if (*cursor != ',') {
                for (;;) {
                    cursor = ::nfs::Opaque(cursor);
                    if (*cursor == '\0') {
                        break;
                    }
                    const char next = cursor[1];
                    ++cursor;
                    if (next == ',') {
                        break;
                    }
                }
            }
            *cursor = '\0';
            *entry = ::nfs::Named<ToLongFn>(&::nfs::str::ToLong)(start);
            start = cursor + 1;
            ++entry;
        }
    }
    return 0;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00795290, nfs::net::LoadTierPoints_795290);
NFS_DIAGNOSTIC_CODE(0x00795290, nfs::net::LoadTierPoints_795290);
