#include "game/net/rooms/lobby_session.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
int BuildStatusLine_847320(void* session, void* name, unsigned code, const char* answer, int present, unsigned detail);
}  // namespace nfs::net



// 0x00848850 -- 296 bytes, cdecl, bare `ret` at 0x0084890D and its three
// siblings, six stack words. Callers: 0x00837EE0 and 0x008382B0.
//
// The frame is one slot -- the `push ecx` at 0x00848850 -- and the four saved
// registers behind it. Counting from the return address, the arguments are
// the session at +0x04 (esi, 0x0084885F), a record at +0x08 (edi,
// 0x008488D4), the answer kind at +0x0C (eax, 0x00848851), two words at +0x10
// and +0x14 that go straight on to 0x00846D50, and a run in seconds at +0x18.
//
// The kind picks the answer text out of the four-entry table at 0x0090D38C
// before anything is checked (0x00848855) -- "Y", "N", "" and "B" -- and it
// picks everything else too:
//
//   * 0x00848865 `cmp eax,0x2`. Kind 2 files its request under slot 1 and the
//     rest under slot 6; only the second arm bounds-checks the kind, and it
//     does so *after* the call (0x008488B0), answering -3 above three.
//   * the jump table at 0x00848978. Kind 0 sets the "present" flag that
//     0x00847320 turns into one more key; kind 2 swaps the message code from
//     'RRSP' (0x52525350) to 'RDEM' (0x5244454D); kinds 1 and 3 do neither.
//   * the jump table at 0x00848988, once the status line has been sent and
//     answered zero. Kind 1 and kind 2 retire the record through 0x008474E0
//     with 0x40000 and 0x80000; kinds 0 and 3 rewrite the record's own flag
//     word at +0xF8, and only when 0x40000 is already in it -- `test
//     eax,0x40000` clears CF, so the `jbe` at 0x00848919 and 0x0084893C is a
//     `je`. Kind 0 clears 0xC0000 and sets 0x4, kind 3 clears 0x40000 and
//     sets 0x200.
//
// The record is handed to 0x00847320 as the name it appends to the line, and
// the flag word at +0xF8 belongs to the same object; 0x00837EE0 reaches both
// through the same pointer.

namespace nfs::net {
namespace {

// 0x00846D50 -- cdecl in its stack half, `ret` bare, plus three registers:
// the run in seconds in eax, the session in esi and the slot in edi. Ours:
// nfs::net::FileRequest_846d50. The address goes in edx because eax carries
// an argument. Same thunk as in net/senddocument.cpp, same order.
__attribute__((naked)) int FileRequest_846d50(int, void*, unsigned, void*,
                                              void*) {
    __asm__ volatile("push %%esi\n\t"
                     "push %%edi\n\t"
                     "mov 0xc(%%esp), %%eax\n\t"
                     "mov 0x10(%%esp), %%esi\n\t"
                     "mov 0x14(%%esp), %%edi\n\t"
                     "push 0x1c(%%esp)\n\t"
                     "push 0x1c(%%esp)\n\t"
                     "mov " NFS_ASM_IMM(0) ", %%edx\n\t"
                     "call *%%edx\n\t"
                     "lea 0x8(%%esp), %%esp\n\t"
                     "pop %%edi\n\t"
                     "pop %%esi\n\t"
                     "ret" ::"i"(0x00846d50u));
    __builtin_unreachable();
}

// 0x00847320 -- cdecl, six stack words. Ours:
// nfs::net::BuildStatusLine_847320.
using StatusLineFn = int(void* session, void* name, unsigned code,
                         const char* answer, int present, unsigned detail);
// 0x008474E0 -- cdecl, three stack words. Ours:
// LobbySession::RetireRosterFlags.

// The four answer texts, one word each: "Y", "N", "" and "B".
constexpr auto kAnswerTable = NFS_DATA_LOCATION(data_0090D38C);

// 'RRSP' and 'RDEM' with the bytes the other way up, the spelling
// 'GRSP' and 'GRVK' have elsewhere in this corner.
constexpr unsigned kCodeDefault = 0x52525350u;
constexpr unsigned kCodeWithdraw = 0x5244454du;

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

int AnswerPeerRequest_848850(void* session, void* record, unsigned kind,
                             void* first, void* second, int seconds) {
    // Read before the bounds check, exactly as 0x00848855 has it.
    const char* const answer =
        *reinterpret_cast<const char* const*>(NFS_LOCATION_ADDRESS(kAnswerTable) + kind * 4u);

    unsigned detail;
    if (kind == 2u) {
        detail = static_cast<unsigned>(
            FileRequest_846d50(seconds, session, 1u, first, second));
    } else {
        detail = static_cast<unsigned>(
            FileRequest_846d50(seconds, session, 6u, first, second));
        if (kind > 3u) {
            return -3;
        }
    }

    int present = 0;
    unsigned code = kCodeDefault;
    if (kind == 0u) {
        present = 1;
    } else if (kind == 2u) {
        code = kCodeWithdraw;
    }

    const int status = ::nfs::Named<StatusLineFn>(&::nfs::net::BuildStatusLine_847320)(
        session, record, code, answer, present, detail);
    if (status != 0) {
        return status;
    }

    switch (kind) {
        case 0u: {
            const unsigned flags = At<unsigned>(record, 0xf8);
            if ((flags & 0x40000u) != 0u) {
                At<unsigned>(record, 0xf8) = (flags & 0xfff3ffffu) | 0x4u;
            }
            break;
        }
        case 1u:
            LobbySession::RetireRosterFlags(
                LobbySession::Borrow(session), static_cast<const char*>(record), 0x40000u);
            break;
        case 2u:
            LobbySession::RetireRosterFlags(
                LobbySession::Borrow(session), static_cast<const char*>(record), 0x80000u);
            break;
        default: {
            const unsigned flags = At<unsigned>(record, 0xf8);
            if ((flags & 0x40000u) != 0u) {
                At<unsigned>(record, 0xf8) = (flags & 0xfffbffffu) | 0x200u;
            }
            break;
        }
    }

    return status;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00848850, nfs::net::AnswerPeerRequest_848850);
NFS_DIAGNOSTIC_CODE(0x00848850, nfs::net::AnswerPeerRequest_848850);
