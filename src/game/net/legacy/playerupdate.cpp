#include "core/original_data/shared/mixed_record_tokens.h"
#include "core/original_data/shared/online_mixed_operands.h"
#include "game/net/rooms/membership_records.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/net/sessions/session_request_queue.h"
#include "game/net/sessions/session_channel_slots.h"
#include "game/string/byte_string.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
int UnpackFields_83b8a0(const char* text, void* buffer, int size, const char* format);
}  // namespace nfs::net
namespace nfs::str {
int ParseInt(const char* text, int fallback);
}  // namespace nfs::str
namespace nfs::sweep49 {
void Update_8450a0(void* session, int key, int value, int extra);
}  // namespace nfs::sweep49



// One body: 0x00853F70, the handler that folds one player line into the
// session and, when the room it names has changed, tells everyone about it.
//
// It does four things in order.
//
// The line itself goes through 0x00845BF0 into the record at self+0x15A0, and
// the field the message calls "C" goes through 0x0083B8A0 into the nine words
// at self+0x1810 -- the format "l*" is one long and then the same again until
// the 0x24 bytes are full.
//
// Then three numbers are read out of the message: "RI" and "RT" default to
// zero, "RG" defaults to -1.
//
// Then the four 0xD4-byte records starting at self+0x1D48 are pruned. Each
// carries a name at +0x28, and the four names it is allowed to carry are the
// 0x24-byte strings at self+0x16E4. A record whose name is not one of the four
// is zeroed whole -- 0x35 words, which is exactly 0xD4 bytes. The comparison is
// MSVC's own inlined bStrCmp, two bytes a turn; it is written out here as a
// loop for the same reason the original wrote it inline: it makes no call
// there.
//
// Finally the event 0x75736572 is dispatched, and if "RI" differs from what the
// session already holds at +0x17E4, the new triple is published through
// 0x008450A0, the "RM" text is copied to self+0x17EC, the "RF" mask to
// self+0x17E8, the event 0x6D6F7665 is dispatched and the channels are swept
// twice -- once for channel 1 and once for channel 4.
//
// 0x75736572 and 0x6D6F7665 are four-character tags stored low byte first.
// They are left as numbers on purpose: reading them as text gives "resu" and
// "evom" one way round and "user" and "move" the other, and guessing which is
// which would be inventing a name.
//
// The original wraps the body in a /GS stack cookie -- `mov eax,ds:0x906980`
// into the slot below the frame and `call 0x007D6CB0` before the return. We do
// not reproduce it: the module has no __security_check_cookie of its own and
// the check is not part of what the function computes, the same choice as
// src/game/net/legacy/hostlist.cpp and src/game/net/legacy/servicestart.cpp.
//
// Nothing calls it directly -- the address is reached through a handler table
// -- and no path puts a deliberate value in eax, so it is written `void`.
//
// A note on the calls below. Where the address is one the module has already
// replaced the call is written `CodeAt` and not `OriginalAt`: the two differ
// only in what they assert, and `make abi` refuses OriginalAt on an address we
// have replaced. Only 0x00844970 is still the game's.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// `rep stos` over whole words, written as the instruction the original uses:
// at -O3 a loop or an initialiser would become a call to memset.
void ZeroWords(void* destination, unsigned words) {
    void* to = destination;
    unsigned count = words;
    unsigned value = 0;
    __asm__ __volatile__("rep stosl"
                         : "+D"(to), "+c"(count), "+a"(value)
                         :
                         : "memory");
}

// MSVC's inlined bStrCmp: equal answers zero.
bool SameText(const char* left, const char* right) {
    for (;;) {
        const char one = *left;
        if (one != *right) {
            return false;
        }
        if (one == '\0') {
            return true;
        }
        ++left;
        ++right;
        __asm__("" : "+r"(left), "+r"(right));
    }
}

// 0x00845BF0 -- cdecl, two stack words: read the player line into the record.
// Ours: nfs::net::LobbyMemberRecord::Read.

// 0x0083A670 -- cdecl, two stack words: the named value inside the message
// text, or null. Ours: ::nfs::net::ParameterLookup::Find.

// 0x0083B8A0 -- cdecl, four stack words. Ours:
// nfs::net::UnpackFields_83b8a0.
using UnpackFn = int(const char* text, void* buffer, int size,
                     const char* format);

// 0x0083ABC0 -- cdecl, two stack words. Ours: nfs::str::ParseInt.
using ParseIntFn = int(const char* text, int fallback);

// 0x0083B210 -- cdecl, four stack words. Ours:
// ::nfs::net::ParameterValueReader::Read.

// 0x007C64E0 -- cdecl, three stack words. Ours:
// ::nfs::str::bytes::CopyPadded.

// 0x008450A0 -- cdecl, four stack words. Ours: nfs::sweep49::Update_8450a0.
using PublishFn = void(void* session, int key, int value, int extra);


constexpr auto kKeyFields = NFS_DATA_LOCATION(sharedSingleLetterC);  // "C"
constexpr auto kKeyRoomId = NFS_DATA_LOCATION(rdata_008C747C, 0x38);  // "RI"
constexpr auto kKeyRoomTag = NFS_DATA_LOCATION(rdata_008C747C, 0x34);  // "RT"
constexpr auto kKeyRoomGroup = NFS_DATA_LOCATION(rdata_008C747C, 0x28);  // "RG"
constexpr auto kKeyRoomName = NFS_DATA_LOCATION(rdata_008C747C, 0x30);  // "RM"
constexpr auto kKeyRoomFlags = NFS_DATA_LOCATION(rdata_008C747C, 0x2c);  // "RF"
constexpr auto kFormatLongs = NFS_DATA_LOCATION(longListFilterFormat);  // "l*"
constexpr auto kEmpty = NFS_DATA_LOCATION(sharedZeroSentinel);        // ""

constexpr unsigned kPlayerLine = 0x15a0u;
constexpr unsigned kFieldWords = 0x1810u;
constexpr unsigned kAllowedNames = 0x16e4u;
constexpr unsigned kAllowedStride = 0x24u;
constexpr int kAllowedCount = 4;

constexpr unsigned kRoomSlots = 0x1d48u;
constexpr unsigned kRoomStride = 0xd4u;
constexpr unsigned kRoomSlotName = 0x28u;
constexpr int kRoomSlotCount = 4;

constexpr unsigned kHeldRoomId = 0x17e4u;
constexpr unsigned kHeldRoomFlags = 0x17e8u;
constexpr unsigned kHeldRoomName = 0x17ecu;

constexpr unsigned kTagUser = 0x75736572u;
constexpr unsigned kTagMove = 0x6d6f7665u;

constexpr unsigned kNameBytes = 0x24u;

}  // namespace

// 0x00853F70. cdecl, three stack words, plain `ret`.
void ApplyPlayerUpdate_853f70(void* session, const char* text,
                              unsigned carried) {
    LobbyMemberRecord::Read(
        reinterpret_cast<LobbyMemberRecord*>(&At<char>(session, kPlayerLine)), text);

    ::nfs::Named<UnpackFn>(&::nfs::net::UnpackFields_83b8a0)(
        ::nfs::net::ParameterLookup::Find(text, Text(NFS_LOCATION_ADDRESS(kKeyFields))),
        &At<char>(session, kFieldWords), static_cast<int>(kNameBytes),
        Text(NFS_LOCATION_ADDRESS(kFormatLongs)));

    const int roomId = ::nfs::Named<ParseIntFn>(&::nfs::str::ParseInt)(
        ::nfs::net::ParameterLookup::Find(text, Text(NFS_LOCATION_ADDRESS(kKeyRoomId))), 0);
    const int roomTag = ::nfs::Named<ParseIntFn>(&::nfs::str::ParseInt)(
        ::nfs::net::ParameterLookup::Find(text, Text(NFS_LOCATION_ADDRESS(kKeyRoomTag))), 0);
    const int roomGroup = ::nfs::Named<ParseIntFn>(&::nfs::str::ParseInt)(
        ::nfs::net::ParameterLookup::Find(text, Text(NFS_LOCATION_ADDRESS(kKeyRoomGroup))), -1);

    // Prune the four slots: a name that is not one of the four allowed ones
    // takes its whole record with it.
    unsigned char* slot = &At<unsigned char>(session, kRoomSlots);
    for (int left = kRoomSlotCount; left != 0; --left) {
        bool allowed = false;
        const unsigned char* allowedName =
            &At<unsigned char>(session, kAllowedNames);
        for (int index = 0; index < kAllowedCount; ++index) {
            if (SameText(reinterpret_cast<const char*>(slot + kRoomSlotName),
                         reinterpret_cast<const char*>(allowedName))) {
                allowed = true;
                break;
            }
            allowedName += kAllowedStride;
        }
        if (!allowed) {
            ZeroWords(slot, 0x35u);
        }
        slot += kRoomStride;
    }

    ::nfs::net::SessionRequestQueue::Dispatch(
        static_cast<::nfs::net::SessionRequestQueue*>(session), 0u, 4,
        kTagUser, carried, reinterpret_cast<unsigned>(text));

    if (roomId == At<int>(session, kHeldRoomId)) {
        return;
    }

    char name[kNameBytes];
    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(text, Text(NFS_LOCATION_ADDRESS(kKeyRoomName))), name,
        static_cast<int>(kNameBytes), Text(NFS_LOCATION_ADDRESS(kEmpty)));

    const unsigned flags = ::nfs::net::ParameterValueReader::ParseFlagMask(
        ::nfs::net::ParameterLookup::Find(text, Text(NFS_LOCATION_ADDRESS(kKeyRoomFlags))), 0u);

    At<int>(session, kHeldRoomId) = roomId;
    ::nfs::Named<PublishFn>(&::nfs::sweep49::Update_8450a0)(session, roomId, roomTag, roomGroup);

    ::nfs::str::bytes::CopyPadded(
        &At<char>(session, kHeldRoomName), name, kNameBytes);

    At<unsigned>(session, kHeldRoomFlags) = flags;
    ::nfs::net::SessionRequestQueue::Dispatch(
        static_cast<::nfs::net::SessionRequestQueue*>(session), 0u, 4,
        kTagMove, 0u,
        reinterpret_cast<unsigned>(&At<char>(session, kHeldRoomName)));

    ::nfs::net::SessionChannelSlots::Clear(session, 1);
    ::nfs::net::SessionChannelSlots::Clear(session, 4);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00853f70, nfs::net::ApplyPlayerUpdate_853f70);
NFS_DIAGNOSTIC_CODE(0x00853f70, nfs::net::ApplyPlayerUpdate_853f70);
