#include "game/audio/banks/message_bank_layout.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// ReadRowBit, EA library unit 22.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x0083325A -- read one bit out of a bitmap that a row descriptor selects.
//
// The database record for this address runs to 0x008332F6, but the body ends
// at the `ret` on 0x0083329C. 0x0083329D opens a second function -- it reads
// its object in esi and a second descriptor in edx, neither of which this one
// touches -- and that one calls this one at 0x008332BC. Only
// 0x0083325A..0x0083329C is replaced here; the boundary at 0x0083329D is
// reported rather than taken.
//
// MSVC handed the two pointers out in registers: the descriptor in eax, the
// owner in ecx, and the bit index on the stack. GCC's regparm(3) fills eax,
// edx and ecx in that order, so the declaration carries a third parameter that
// lands in edx and is never read -- the original writes edx with
// `movzx edx,[ecx+0xA]` before anything else, so nothing arrives there.
//
//     limit = (short)[descriptor+6]      signed
//     rows  = (unsigned short)[owner+0xA]
//     if (rows <= limit) return 0;
//     index += (unsigned char)[owner+5] * limit
//     byte  = 0x00832F04(owner)[index / 8]
//     return byte & (1 << (index % 8))
//
// The division is `idiv` on a signed value, so a negative index truncates
// toward zero and the remainder keeps its sign -- `shl dl,cl` then shifts by
// the low five bits of a negative remainder, which is the original's behaviour
// and is reproduced by writing the arithmetic signed.
//
// 0x00832F04 is cdecl with one argument and `ret 0`: the `push ecx` before it
// is the argument and the `pop ecx` after it is the cleanup, not a save.
//
// The answer is the masked byte, not a boolean: callers test it against zero.
// ---------------------------------------------------------------------------
int NFS_REGPARM3 ReadRowBit_83325a(void* descriptor, int unused_edx, void* owner,
                                   int index) {
    static_cast<void>(unused_edx);

    const int limit = *reinterpret_cast<short*>(
        static_cast<unsigned char*>(descriptor) + 6);
    const int rows = At<unsigned short>(owner, 0x0a);
    if (rows <= limit) {
        return 0;
    }

    const int bit = index + static_cast<int>(At<unsigned char>(owner, 0x05)) * limit;
    const unsigned char* bitmap =
        MessageBankLayout::RowEnd(owner);
    const int byte = bitmap[bit / 8];
    const unsigned char mask = static_cast<unsigned char>(1u << (bit % 8));
    return byte & mask;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0083325a, nfs::audio::ReadRowBit_83325a);
NFS_DIAGNOSTIC_CODE(0x0083325a, nfs::audio::ReadRowBit_83325a);
