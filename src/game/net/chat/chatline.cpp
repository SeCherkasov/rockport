#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/online_mixed_operands.h"
#include "game/frontend/online/online_contact_ui_state.h"
#include "game/frontend/online/session_status.h"
#include "game/frontend/online/lobby_chat_dialog.h"
#include "game/net/sessions/document_pending_entries.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/net/parameters/utf8_byte_mapping.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net
namespace nfs::str {
char* Concat(char* dst, const char* head, const char* tail);
}  // namespace nfs::str



// Two bodies: 0x00540E30 and 0x00540F90, the members that take the first
// unread entry of the message list and lay it out as one line of the box they
// are called on. The second is the first without the flag, the showing word
// and the test for an unread entry; the layout below is shared.
//
// thiscall with no stack arguments -- the object arrives in ecx and the frame
// is the aligned kind, `push ebp; mov ebp,esp; and esp,-8`, after which MSVC
// saves ebp with a second push and takes the register for the object. Nothing
// here is read through a frame pointer.
//
// The line is built in three 0x100-byte buffers that sit one after another in
// the frame, with the three words in front of the first one being one small
// structure handed to 0x0083DF40 by address:
//
//   text    " " then the name at 0x0091C39C then "> "
//   field   the entry's "BODY", or "Not Present" when it has none
//   scratch the identity map, byte i holding i, that 0x0083DF40 folds the
//           code points 0..0xFF through (`mov BYTE PTR [esp+eax+0x218],al`
//           at 0x00540F20 and 0x00541060)
//
// 0x0083DF40 then appends the field to the end of the text, with the room that
// is left of the 0xFF the text may hold.
//
// Two things about the original are kept as they stand. It measures the text
// twice, with two identical inlined strlen loops, and it fills the third
// buffer with a byte loop where the other two get `rep stos` -- neither
// changes what comes out, and both are written here the way they read. The
// fill is not a clear: a zeroed map folds every character of the body to the
// terminator, and the line came out as the speaker's name alone.
//
// A note on the calls below. Where the address is one the module has already
// replaced the call is written `CodeAt` and not `OriginalAt`: the two differ
// only in what they assert, and `make abi` refuses OriginalAt on an address we
// have replaced. 0x00572E80 and 0x0083DF40 are still the game's.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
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

// The strlen MSVC inlined here. Written out rather than called: the original
// makes no call there, and the barrier keeps GCC from recognising the shape
// and putting one back.
unsigned TextLength(const char* text) {
    const char* cursor = text;
    while (*cursor != '\0') {
        ++cursor;
        __asm__("" : "+r"(cursor));
    }
    return static_cast<unsigned>(cursor - text);
}

// 0x00572E80 -- cdecl, two stack words: set or clear one bit of the flag word
// at 0x0091D264 and raise the watchers when it actually changed. Ours:
// nfs::frontend::SetStatusBit_572e80.

// 0x00837530 -- cdecl, one stack word: how many entries are still unread.
// Ours: nfs::net::Remaining_837530.

// 0x00837410 -- cdecl, three stack words: the first unread entry at or after
// `start`, marked read on the way out. Ours: nfs::net::First_837410.

// 0x00460ED0 -- bStrCat, cdecl, three stack words: destination, head, tail.
// Ours: nfs::str::Concat.
using ConcatFn = char*(char* destination, const char* head, const char* tail);

// 0x0083A670 / 0x0083B210 -- the named value and its copy. Ours:
// ::nfs::net::ParameterLookup::Find and
// ::nfs::net::ParameterValueReader::Read.


constexpr auto kParser = NFS_DATA_LOCATION(bss_0091C398);

constexpr auto kArrow = NFS_DATA_LOCATION(chatArrowText);    // "> "
constexpr auto kMissing = NFS_DATA_LOCATION(notPresentText);  // "Not Present"
constexpr auto kKeyBody = NFS_DATA_LOCATION(bodyFieldToken);  // "BODY"

constexpr unsigned kEntryText = 0x14u;

constexpr unsigned kLineBytes = 0x100u;

// The layout both bodies share, from the entry on.
void AppendEntryBody(void* self, void* entry) {
    char text[kLineBytes];
    text[0] = ' ';
    text[1] = '\0';
    ZeroWords(text + 2, (kLineBytes - 4u) / 4u);
    text[kLineBytes - 2u] = '\0';
    text[kLineBytes - 1u] = '\0';

    ::nfs::Named<ConcatFn>(&::nfs::str::Concat)(text, text, &reinterpret_cast<::nfs::copy::Bss_0091C39C*>(NFS_AT(bss_0091C39C))->name_prefix[0]);
    ::nfs::Named<ConcatFn>(&::nfs::str::Concat)(text, text, Text(NFS_LOCATION_ADDRESS(kArrow)));

    char field[kLineBytes];
    field[0] = ' ';
    field[1] = '\0';
    ZeroWords(field + 2, (kLineBytes - 4u) / 4u);
    field[kLineBytes - 2u] = '\0';
    field[kLineBytes - 1u] = '\0';

    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(
            At<const char*>(entry, kEntryText), Text(NFS_LOCATION_ADDRESS(kKeyBody))),
        field, static_cast<int>(kLineBytes), Text(NFS_LOCATION_ADDRESS(kMissing)));

    char scratch[kLineBytes];

    ::nfs::net::Utf8ByteRange state{
        0u, 0xffu, reinterpret_cast<const unsigned char*>(scratch)};

    // The original fills this one a byte at a time, not with `rep stos`, and
    // each byte with its own index.
    for (unsigned index = 0; index < kLineBytes; ++index) {
        scratch[index] = static_cast<char>(index);
        __asm__("" : "+r"(index));
    }

    // The original measures the text twice, with two identical inlined loops:
    // one for the room that is left and one for where to append. It is the
    // same number both times.
    const unsigned taken = TextLength(text);
    ::nfs::net::Utf8ByteMapping::Fold(
        text + taken, static_cast<int>(0xffu - taken), field, 0, &state);

    ::nfs::frontend::LobbyChatDialog::AppendWrappedMessage(
        static_cast<::nfs::frontend::LobbyChatDialog*>(self), text);
}

}  // namespace

// 0x00540E30. thiscall, no stack arguments, plain `ret`.
void NFS_THISCALL AppendFirstMessageBody_540e30(void* self) {
    ::nfs::frontend::session_status::SetBit(0, 0);

    void* const parser = Global<void*>(NFS_LOCATION_ADDRESS(kParser));
    ::nfs::frontend::OnlineContactUiState::RefreshPending() = 1;
    if (::nfs::net::DocumentPendingEntries::CountUnread(
            static_cast<::nfs::net::DocumentPendingEntries*>(parser)) == 0) {
        return;
    }

    AppendEntryBody(self, ::nfs::net::DocumentPendingEntries::FirstUnread(
                              static_cast<::nfs::net::DocumentPendingEntries*>(
                                  Global<void*>(NFS_LOCATION_ADDRESS(kParser))), 0, 1));
}

// 0x00540F90. thiscall, no stack arguments, plain `ret`.
void NFS_THISCALL AppendFirstMessageBody_540f90(void* self) {
    AppendEntryBody(self, ::nfs::net::DocumentPendingEntries::FirstUnread(
                              static_cast<::nfs::net::DocumentPendingEntries*>(
                                  Global<void*>(NFS_LOCATION_ADDRESS(kParser))), 0, 1));
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00540e30, nfs::net::AppendFirstMessageBody_540e30);
NFS_DIAGNOSTIC_CODE(0x00540e30, nfs::net::AppendFirstMessageBody_540e30);
NFS_BIND_CODE(0x00540f90, nfs::net::AppendFirstMessageBody_540f90);
NFS_DIAGNOSTIC_CODE(0x00540f90, nfs::net::AppendFirstMessageBody_540f90);
