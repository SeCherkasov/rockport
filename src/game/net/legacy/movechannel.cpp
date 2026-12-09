#include "game/net/sessions/session_request_queue.h"
#include "game/net/sessions/session_channel_slots.h"
#include "game/string/byte_string.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep49 {
void Update_8450a0(void* session, int key, int value, int extra);
}  // namespace nfs::sweep49



// The 'move' step of the messaging link: the link takes a new place and
// name, tells its handlers and cycles its channel. The one caller is
// 0x008541E0. Belongs next to net/eesendrequest.cpp and
// net/handlertable.cpp, whose bodies it calls.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x008450A0 -- cdecl, four words.
using Publish853180Fn = void(void* owner, int first, int second, int third);

constexpr unsigned kMove853180 = 0x6d6f7665u;  // 'move'

// 0x00853180, 92 bytes. Moves the link. The link in esi and three words
// in eax, edx and ecx (all four pushed at 0x00853181..0x00853184 before
// anything writes them), then two cdecl words (the name and a word kept
// at +0x17E8), bare `ret` behind a tail jump; the answer of the last
// 0x00844970 in eax, which the caller at 0x008542F9 does not read.
//
// 0x00853185..0x0085319E: eax goes to +0x17E4, the four go on to
//   0x008450A0 as (esi, eax, edx, ecx), the name is copied to +0x17EC
//   (0x24 bytes at most).
// 0x008531A3..0x008531D7: the word goes to +0x17E8, 'move' is dispatched
//   with kind 4 and the name, and the channel is set to 1 and then 4 (the
//   second as a tail jump over the caller's own two words).
int Move_853180Body(int third, void* link, int first, int second,
                    const char* name, unsigned word) {
    At<int>(link, 0x17e4) = first;
    ::nfs::Named<Publish853180Fn>(&::nfs::sweep49::Update_8450a0)(link, first, second, third);
    char* const kept = static_cast<char*>(link) + 0x17ec;
    ::nfs::str::bytes::CopyPadded(kept, name, 0x24u);
    At<unsigned>(link, 0x17e8) = word;
    ::nfs::net::SessionRequestQueue::Dispatch(
        static_cast<::nfs::net::SessionRequestQueue*>(link), 0u, 4,
        kMove853180, 0u, reinterpret_cast<unsigned>(kept));
    ::nfs::net::SessionChannelSlots::Clear(link, 1);
    return ::nfs::net::SessionChannelSlots::Clear(link, 4);
}

}  // namespace

// Outside the unnamed namespace: a replacement declared inside one has no
// external symbol and `make abi` reports it missing from the module. The
// family's order is ecx, esi, eax, edx, then the stack words.
NFS_TAKE_ECX_ESI_EAX_EDX_CDECL_R(2, int, Move_853180,
                                 ([[maybe_unused]] const char* name,
                                  [[maybe_unused]] unsigned word),
                                 Move_853180Body)

}  // namespace nfs::net

NFS_BIND_CODE(0x00853180, nfs::net::Move_853180);
NFS_DIAGNOSTIC_CODE(0x00853180, nfs::net::Move_853180);
