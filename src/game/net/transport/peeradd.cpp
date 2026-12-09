#include "game/net/parameters/binary_parameter.h"
#include "game/net/sessions/session_ring_owner.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/sessions/pending_request_list.h"
#include "game/net/parameters/parameter_text_editor.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/memory/runtime_memory.h"
#include "game/net/sessions/sessionrecords.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
int NFS_THISCALL Insert_78fcb0(void* self, void* first, void* second);

}  // namespace nfs::net
namespace nfs::stl {
unsigned NFS_THISCALL RingPositionOf(const void* self, const void* node);
}  // namespace nfs::stl
namespace nfs::str {
int Compare(const char* left, const char* right);
int ParseInt(const char* text, int fallback);
}  // namespace nfs::str



// 0x0079DBD0 -- take one named peer into the object's list, or, when the list
// cannot take it, tell the peer so with a message instead.
//
// thiscall, `ret 0x8` at 0x0079DD2F, 0x0079DE8D and 0x0079DEBC: two stack
// arguments, the peer's name and the key/value text describing it, with the
// object in ecx. The frame is aligned (`and esp,-8`), so the original reaches
// its arguments through ebp.
//
// The MSVC exception prologue (`push -1`, the scope table at 0x008828B7, the
// old `fs:0`) and the try level moved to nought and back at 0x0079DDED and
// 0x0079DE0B are not reproduced: the module is built `-fno-exceptions`. They
// bracket the one allocation on the path, and that allocation answers null
// rather than throwing -- the body checks for null right there.
//
// -- the refusals ------------------------------------------------------------
//
// Four of them, all at the head (0x0079DBF5..0x0079DC1C): a null name, an
// empty name, a null text, an empty text. Each leaves through the plain exit
// without touching anything.
//
// -- the object --------------------------------------------------------------
//
//   +0x08  a second list head, tested for emptiness
//   +0x10  the list of peers this function fills; head, prev at +0x04
//   +0x14  a pointer to this object's own link in some outer list
//   +0x18  a notifier, a plain function pointer, cdecl with four stack words
//   +0x1C  the notifier's fourth argument
//
// -- the three ways out ------------------------------------------------------
//
// The name is looked up in the list first (0x0079DC50): a peer whose game id
// matches and whose name at +0x0C compares equal is already there, and the
// call is over.
//
// Then two conditions send the caller a message rather than a place in the
// list: the singleton at 0x0079CA30 holding -1 at +0x08, and a list already
// 5 long -- 0x0045D3A0 with a null node walks the ring and answers its length.
// The two messages differ only in the attribute word (0x04010020 against
// 0x00010060) and in which of the two 128-byte buffers of the frame they are
// built in; MSVC gave each branch its own buffer and shared the tail with a
// jump, so both are written out here rather than folded into one helper.
//
// Otherwise a 0x28-byte record is allocated, built by 0x007906B0 with the
// two strings and 120.0 (0x42F00000), and linked at the tail of the list.
//
// -- the teardown ------------------------------------------------------------
//
// Whether the list was empty *before* the link is remembered by a `sete` at
// 0x0079DDDA, before the allocation. When it was, and the second list at +0x08
// is empty too, and 0x0078FCB0 refuses the object (-1), the object takes itself
// out of the outer list at +0x14 and the record just built is given back --
// its own +0x20 first, through 0x00652B10, then the record through 0x00652B00.
// Only that path returns without notifying.

namespace nfs::net {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// 0x0083A670 / 0x0083ABC0 -- the key/value reader and the number parser, both
// ours.
using ParseIntFn = int(const char* text, int fallback);
// 0x00460D20 -- bStrCmp, cdecl, two stack words. Ours: nfs::str::Compare.
using StrCmpFn = int(const char* left, const char* right);
// 0x0079CA30 and 0x00794F80 -- singletons, both ours.
// 0x0045D3A0 -- thiscall, one stack word, `ret 0x4`. Ours:
// nfs::stl::RingPositionOf; with a null node it answers the ring's length.
using RingPositionFn = unsigned NFS_THISCALL(const void* ring,
                                             const void* node);
// The three key/value writers, all ours.
// 0x00793340 -- thiscall, seven stack words, `ret 0x1C`. Ours.
// 0x00652AD0 / 0x00652B00 / 0x00652B10 -- the allocator relays, all ours.
// 0x007906B0 -- thiscall, three stack words, `ret 0xC`: build the peer
// record in the block just allocated. Ours: nfs::net::Build_7906b0.
using BuildPeerFn = void* NFS_THISCALL(void* block, const char* name,
                                       const char* text, float weight);
// 0x0078FCB0 -- thiscall, two stack words, `ret 0x8`. Ours: nfs::net::
// Insert_78fcb0; -1 means it would not take the object.
using InsertFn = int NFS_THISCALL(void* self, void* first, void* second);
// The notifier at +0x18: cdecl, four stack words.
using NotifyFn = void(const char* name, int game, int zero, void* tail);

constexpr unsigned kTextBytes = 0x80;

// `char buffer[0x80] = "";` as MSVC spells it: the first byte on its own, then
// the remaining 0x7F as 0x1F dwords, a word and a byte.
inline void ClearText(char* text) {
    text[0] = '\0';
    ::nfs::ZeroWordsBlock(text + 1, 0x1fu);
    text[0x7d] = '\0';
    text[0x7e] = '\0';
    text[0x7f] = '\0';
}

}  // namespace

void NFS_THISCALL AddOrNotifyPeer_79dbd0(void* self, const char* name,
                                         const char* description) {
    if (name == nullptr || *name == '\0' || description == nullptr ||
        *description == '\0') {
        return;
    }

    const int game = ::nfs::Named<ParseIntFn>(&::nfs::str::ParseInt)(
        ::nfs::net::ParameterLookup::Find(description, Text(NFS_AT(rdata_008B6CAC))),
        0);

    void* const head = static_cast<unsigned char*>(self) + 0x10;
    for (void* peer = At<void*>(self, 0x10); peer != head;
         peer = At<void*>(peer, 0x00)) {
        if (game == At<int>(peer, 0x08) &&
            ::nfs::Named<StrCmpFn>(&::nfs::str::Compare)(
                name, reinterpret_cast<const char*>(
                          static_cast<unsigned char*>(peer) + 0x0c)) == 0) {
            return;
        }
    }

    auto* const shared = ::nfs::net::RosterOwnerPrefix::Instance();
    // The original also tests `shared + 8` against null at 0x0079DC88 -- a
    // folded accessor's own guard on a pointer that is a base plus eight and
    // so never null. It is left out because writing it produces a warning and
    // no code.
    if (SessionSignedWord(shared->member_08.field_00) != -1) {
        if (*name == '\0') {
            return;
        }

        alignas(4) char text[kTextBytes];
        ClearText(text);
        ::nfs::net::ParameterTextEditor::PutInteger(text, kTextBytes,
                                                 Text(NFS_AT(rdata_008B6E6C)), game);
        ::nfs::net::PutEscapedParameter(text, kTextBytes,
                                                Text(NFS_AT(rdata_0089E98C)), name);
        ::nfs::net::BinaryParameter::WriteFlagLetters(text, kTextBytes,
                                               Text(NFS_AT(rdata_008B6E64)), 0x04010020);
        ::nfs::net::PendingRequestList::AllocateAndLink(
            ::nfs::net::LobbyCore::Global(),
            0x6d657367u, text,
            reinterpret_cast<unsigned>(&::nfs::net::LobbyCore::CompletePendingRequest), nullptr, 0u, 0u, 0);
        return;
    }

    if (::nfs::Named<RingPositionFn>(&::nfs::stl::RingPositionOf)(head, nullptr) == 5) {
        if (*name == '\0') {
            return;
        }

        alignas(4) char text[kTextBytes];
        ClearText(text);
        ::nfs::net::ParameterTextEditor::PutInteger(text, kTextBytes,
                                                 Text(NFS_AT(rdata_008B6E6C)), game);
        ::nfs::net::PutEscapedParameter(text, kTextBytes,
                                                Text(NFS_AT(rdata_0089E98C)), name);
        ::nfs::net::BinaryParameter::WriteFlagLetters(text, kTextBytes,
                                               Text(NFS_AT(rdata_008B6E64)), 0x00010060);
        ::nfs::net::PendingRequestList::AllocateAndLink(
            ::nfs::net::LobbyCore::Global(),
            0x6d657367u, text,
            reinterpret_cast<unsigned>(&::nfs::net::LobbyCore::CompletePendingRequest), nullptr, 0u, 0u, 0);
        return;
    }

    // Whether the list was empty is taken before anything is linked into it.
    const bool wasEmpty = At<void*>(self, 0x10) == head;

    void* const block = ::nfs::memory::runtime::Allocate(0x28);
    void* peer = nullptr;
    if (block != nullptr) {
        peer = ::nfs::CodeAt<BuildPeerFn>(0x007906b0u)(block, name, description,
                                                       120.0f);
    }
    if (peer == nullptr) {
        return;
    }

    void* const tail = At<void*>(head, 0x04);
    At<void*>(tail, 0x00) = peer;
    At<void*>(head, 0x04) = peer;
    At<void*>(peer, 0x04) = tail;
    At<void*>(peer, 0x00) = head;

    if (wasEmpty && At<void*>(self, 0x08) ==
                        static_cast<unsigned char*>(self) + 8 &&
        ::nfs::Named<InsertFn>(&::nfs::net::Insert_78fcb0)(
            reinterpret_cast<void*>(::nfs::net::SessionRingOwner::GlobalAddress()),
            CodeAddress<void*>(0x007959b0u), self) == -1) {
        void* const link = At<void*>(self, 0x14);
        void* const next = At<void*>(link, 0x00);
        void* const previous = At<void*>(link, 0x04);
        At<void*>(previous, 0x00) = next;
        At<void*>(next, 0x04) = previous;

        if (At<void*>(peer, 0x20) != nullptr) {
            ::nfs::memory::runtime::Release(At<void*>(peer, 0x20));
        }
        ::nfs::memory::runtime::Release(peer);
        return;
    }

    NotifyFn* const notify = At<NotifyFn*>(self, 0x18);
    if (notify != nullptr) {
        notify(name, game, 0, At<void*>(self, 0x1c));
    }
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0079dbd0, nfs::net::AddOrNotifyPeer_79dbd0);
NFS_DIAGNOSTIC_CODE(0x0079dbd0, nfs::net::AddOrNotifyPeer_79dbd0);
