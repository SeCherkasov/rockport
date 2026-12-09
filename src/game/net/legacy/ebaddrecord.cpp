#include "game/net/rooms/lobby_roster.h"
#include <bit>
#include "game/net/rooms/lobby_session.h"
#include "game/net/containers/network_name_lookup.h"
#include "game/net/sessions/request_completion_session.h"
#include "game/string/byte_string.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

namespace nfs::net {
void* FieldAt8cc_847b60(const void* object);;
using FieldAt8cc_847b60Fn = void*(const void* object);;
}  // namespace nfs::net

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep17 {
int HasRoom_838b90(void* self, unsigned kind);
}  // namespace nfs::sweep17



// 0x00838E70 -- the mirror of src/game/net/rooms/roomrequests.cpp's
// RemoveNamedRecord_837d10 (0x00837D10). Where that one builds a record out of
// a name and a mask and hands it to the removal publisher, this one builds the
// same 0x11C-byte record and hands it -- through 0x00836C90 -- to the addition
// publisher 0x00847BD0. Both live on the same parser object: they read its
// state at +0x0C, its stage at +0x38, its spent handle at +0x10, its session at
// +0x08 and its timeout at +0xB0, and both finish by raising the parser's
// update at 0x008367A0. That is why this body sits in `net` beside them and not
// in the band it was cut from.
//
// The event raised at the end names the pair: 0x61646475 here against the
// 0x64656C75 of the removal -- the bytes of "addu" and "delu" as they lie in
// memory.
//
// Convention. cdecl, plain `ret`, six stack arguments, all six read:
//
//   +0x08 parser      (ebx)          +0x14 extra bits    (`mov dx,[ebp+0x14]`)
//   +0x0C name                       +0x18 first callback word
//   +0x10 mask        (esi)          +0x1C second callback word
//
// No register is read before it is written, so nothing outside the convention
// comes in. The answers are -110 (the parser is shut down), -4 (the stage is
// not two and the mask is not the identify bit), -5 (0x00838B90 refuses the
// room), -1 (the parser's handle at +0x10 is spent) and 0.
//
// The original wraps the whole body in a /GS stack cookie -- `mov
// eax,ds:0x906980` into the slot just under the aligned frame at 0x00838E7C and
// `call 0x007D6CB0` before every one of its nine returns. We do not reproduce
// it: the module has no __security_check_cookie of its own and the check is not
// part of what the function computes. The same choice as roomrequests.cpp,
// servicestart.cpp and hostlist.cpp.
//
// The two 0x11C-byte records this body carries are the original's own two stack
// blocks: the one zeroed by the `rep stos` at 0x00838E9C (`previous` below) and
// the one built at 0x00839075 (`built`). 0x00836C90 takes both by value --
// 0x008390B6 and 0x008390CC open 0x11C bytes each and fill them with `rep movs`
// before pushing the parser -- so they are declared by value here too.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

constexpr unsigned kRecordWords = 0x47u;   // 0x11C bytes
constexpr unsigned kRecordFlags = 0xf8u;   // the flag word inside one

struct Record {
    unsigned word[kRecordWords];
};

// 0x00847B60 -- cdecl, one stack word, plain `ret`: the list a session keeps at
// +0x8CC. Ours: nfs::net::FieldAt8cc_847b60.
using ListOfFn = void*(void* session);


// 0x00838B90 -- cdecl, two stack words, plain `ret`: whether the parser has
// room for one more record of this kind. Ours: nfs::sweep17::HasRoom_838b90.
using HasRoomFn = int(void* parser, unsigned mask);

// 0x007C64E0 -- cdecl, three stack words. Ours: ::nfs::str::bytes::CopyPadded.
// 0x00847BD0 -- cdecl, five stack words. Ours:
// nfs::net::LobbySession::PublishRosterAddition.

// 0x00836C90 -- cdecl, one stack word and two records by value, plain `ret`:
// merge the built record over what the store already holds and publish the
// result; answers the store entry it ended up on, or null. Ours:
// nfs::net::RequestCompletionSession::ReconcileRosterRecords.

// 0x008367A0 -- cdecl, one stack word. Ours: nfs::sweep17::RaiseUpdate_8367a0.

constexpr unsigned kFlagIdentified = 0x100000u;
constexpr unsigned kFlagIgnored = 0x200u;
constexpr unsigned kFlagIdentifyPending = 0x900000u;

constexpr unsigned kEventAddUser = 0x61646475u;

}  // namespace

// 0x00836950 -- the one call in this file C++ cannot make on its own. MSVC 7.1
// gave it the parser in edi and left the other two on the stack: its first
// instruction is `test edi,edi` at 0x00836951 and edi is never written above
// it, while `mov esi,[esp+0x1c]` at 0x0083699D reaches the first stack word.
// 0x00838E70 loads it with `mov edi,ebx` at 0x00838EDB, right before the call.
//
// What it does with them is a walk of the parser's own list at +0xCC looking
// for the name, so that a rename that comes in outside stage two is still
// recorded. Nothing here reads its answer.
NFS_PASS_EDI_CDECL_R(2, void, RecordNameOutOfStage,
                     (const char*, unsigned, void*), 0x00836950u)

// 0x00838E70. cdecl, six stack words, plain `ret`.
int RequestCompletionSession::AddNamedRecord(
    RequestCompletionSession* parser, const char* name, unsigned mask,
    unsigned extra, void* first, void* second) {
    Record previous;
    ::nfs::ZeroWordsBlock(previous.word, kRecordWords);

    if (At<int>(parser, 0x0c) == 5) {
        return -110;
    }

    if (At<int>(parser, 0x38) != 2) {
        // Outside stage two only the identify bit is taken at all, and it is
        // taken as a note rather than as a record.
        if (mask != kFlagIdentified) {
            return -4;
        }
        RecordNameOutOfStage(name, extra, parser);
    }

    void* const session = At<void*>(parser, 0x08);

    // The `xor edi,edi` at 0x00838EE9 is on both ways into 0x00838EE5, so the
    // entry starts empty however we got here.
    void* entry = nullptr;

    if (::nfs::Named<::nfs::net::FieldAt8cc_847b60Fn>(&::nfs::net::FieldAt8cc_847b60)(session) != nullptr) {
        void* const found =
            ::nfs::net::NetworkNameLookup::FindRecord(session, name);
        if (found != nullptr) {
            void* const subscription = At<void*>(found, 0x100);
            if (subscription != nullptr) {
                entry = subscription;

                if (mask == kFlagIdentified) {
                    // The subscription carries its own sixteen bits at +0x0A.
                    // 0x00838F34 reads them before the merge and 0x00838F3D
                    // writes the merge back; the value read is what the
                    // refusal below is tested against.
                    unsigned const held = At<unsigned short>(entry, 0x0a);
                    At<unsigned short>(entry, 0x0a) =
                        static_cast<unsigned short>(held | extra);

                    void* const record = At<void*>(entry, 0x00);
                    if ((At<unsigned>(record, kRecordFlags) & mask) != 0u) {
                        // Already carried. Nothing new is published; the
                        // parser is told only when the bits actually moved.
                        if ((extra & held) != 0u) {
                            return 0;
                        }
                        ::nfs::net::RequestCompletionSession::PublishUpdate(
                            static_cast<::nfs::net::RequestCompletionSession*>(parser));
                        return 0;
                    }

                    // 0x00838F4B: republish the record the store already holds
                    // with the identify bits set, and say nothing else.
                    Record pending;
                    ::nfs::CopyWords(pending.word, record, kRecordWords);
                    ::nfs::StoreWord(pending.word, kRecordFlags,
                                     kFlagIdentifyPending);
                    LobbySession::PublishRosterAddition(
                        LobbySession::Borrow(session), pending.word, nullptr, nullptr,
                        At<int>(parser, 0xb0));
                    ::nfs::net::RequestCompletionSession::PublishUpdate(
                        static_cast<::nfs::net::RequestCompletionSession*>(parser));
                    return 0;
                }

                void* const record = At<void*>(entry, 0x00);
                if ((At<unsigned>(record, kRecordFlags) & mask) != 0u) {
                    return 0;
                }
            }
        }
    }

    // 0x00838FE6. The ignore bit is always counted against the room; every
    // other kind is counted only for a name the store does not already carry,
    // and then only when the extra word is not 0x40.
    if (mask == kFlagIgnored || (entry == nullptr && extra != 0x40u)) {
        if (::nfs::Named<HasRoomFn>(&::nfs::sweep17::HasRoom_838b90)(parser, mask) == 0) {
            return -5;
        }
    }

    // 0x00839021. A parser whose handle is spent takes nothing but an identify
    // with no callback of its own.
    if (At<int>(parser, 0x10) == -1) {
        if (mask != kFlagIdentified) {
            return -1;
        }
        if (first != nullptr) {
            return -1;
        }
    } else if (first != nullptr) {
        At<void*>(parser, 0x2c) = first;
        At<void*>(parser, 0x28) = second;
    }

    // 0x00839061. The built record starts as a copy of what the store holds --
    // zeroes when it holds nothing -- and then takes the name and the mask.
    if (entry != nullptr) {
        ::nfs::CopyWords(previous.word, At<void*>(entry, 0x00), kRecordWords);
    }

    Record built;
    ::nfs::CopyWords(built.word, previous.word, kRecordWords);
    ::nfs::str::bytes::CopyPadded(
        reinterpret_cast<char*>(built.word), name, 0x21u);
    ::nfs::StoreWord(built.word, kRecordFlags,
                     mask == kFlagIdentified ? kFlagIdentifyPending : mask);

    void* const placed = RequestCompletionSession::ReconcileRosterRecords(
        static_cast<RequestCompletionSession*>(parser),
        std::bit_cast<LobbyRosterRecord>(previous), std::bit_cast<LobbyRosterRecord>(built));
    if (placed == nullptr) {
        return 0;
    }
    if (mask != kFlagIdentified) {
        return 0;
    }

    At<unsigned short>(placed, 0x0a) = static_cast<unsigned short>(
        At<unsigned short>(placed, 0x0a) | static_cast<unsigned short>(extra));

    // 0x00839105. Three words of an otherwise untouched stack block: the code
    // at +0, zero at +8 and zero at +0x14. The rest is whatever the frame
    // held, which is the original's behaviour and not something reproducible;
    // nothing in 0x00836A90 is known to read it.
    unsigned event[6];
    ::nfs::StoreWord(event, 0x00, kEventAddUser);
    ::nfs::StoreWord(event, 0x08, 0u);
    ::nfs::StoreWord(event, 0x14, 0u);
    ::nfs::net::RequestCompletionSession::Complete(
        At<void*>(parser, 0x08),
        reinterpret_cast<::nfs::net::RequestResponse*>(event),
        static_cast<::nfs::net::RequestCompletionSession*>(parser));
    ::nfs::net::RequestCompletionSession::PublishUpdate(
        static_cast<::nfs::net::RequestCompletionSession*>(parser));
    return 0;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00838e70, nfs::net::RequestCompletionSession::AddNamedRecord);
NFS_DIAGNOSTIC_CODE(0x00838e70, nfs::net::RequestCompletionSession::AddNamedRecord);
