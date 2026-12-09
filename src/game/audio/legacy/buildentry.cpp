#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/nodes/audio_node_list.h"
#include "game/audio/banks/message_bank_node_lists.h"
#include "game/audio/memory/audio_record_arena.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/field.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



namespace nfs::audio {

namespace {

// Read a field without ever writing one through the same template, so that no
// two accesses at one offset can be paired off as different types.
template <class T>
inline T Read(const void* base, unsigned offset) {
    T value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

inline void StoreHalf(void* base, unsigned offset, short value) {
    __builtin_memcpy(static_cast<unsigned char*>(base) + offset, &value,
                     sizeof value);
}

}  // namespace

// 0x0081A86B. The seventh body, and the one the six above exist for: it builds
// one entry -- a single allocation carrying a record, a chain of callback
// nodes, and nothing else -- and hangs it off the two lists that own it.
//
// The whole of it runs between 0x0081BCCB and 0x0081BCD9, and every path out
// goes through the second: the two early refusals do not `ret`, they jump to
// the same tail. The original reaches that tail with `jmp`, so whatever
// 0x0081BCD9 leaves in eax is this function's answer as well, and that is why
// this is written as `return CodeAt<int()>(...)` rather than as a void call
// followed by a bare return. Nothing here decides an answer of its own.
//
// `plan` is the third argument and the one everything is read out of:
//
//   +0x1C  short   entries built so far; raised by one at the very end
//   +0x1E  short   how many may be built. Equal is full, and the compare is
//                  signed -- `jge` on two words -- so a negative capacity
//                  refuses everything
//   +0x20  ushort  how many nodes of the first repeating kind
//   +0x22  ushort  how many of the second
//   +0x25  byte    whether the flag node is present
//   +0x26  byte    whether the word-copy node is present
//   +0x28  dword   the callback that goes into the first node
//   +0x2C  dword   passed to 0x00819670 with the block and its size
//   +0x30  dword   how many bytes the block is
//   +0x34  dword   where inside the block the record sits -- an offset, not an
//                  address: the original computes it as `[esi+0x34] + edi`
//   +0x38          a list, reached with `this` in ecx
//
// The record at `block + plan[0x34]` is three words: the plan, the block, and
// the first argument. Every node after it is the same two-word shape -- a
// function and a context -- and the context is always the node itself. The
// four functions written into those slots are the four small bodies above,
// written as the addresses the original writes and not as our own symbols: the
// slot has to keep holding a game address so that the indirect call lands on
// the jump we put there, which is what carries it to us. A pointer to our
// symbol would go straight to our code and step over any plugin sitting on
// that address beside us.
//
// Two things about the walk forward are the original's and are kept:
//
//   the counts at +0x20 and +0x22 are read again on every turn of their loops
//   rather than once into a bound -- the original's `movzx` sits after the
//   call, not before the loop;
//
//   the two variable-length nodes advance by a byte the call just wrote -- at
//   +0x10 for the first kind and +0x18 for the second -- so how far the cursor
//   moves is decided by the callee, not by anything visible here. Reading that
//   byte before the call instead of after would put the next node in the wrong
//   place and silently overlap two of them.
//
// The second argument is never touched. The original reads [esp+4] and
// [esp+0xC] and nothing between them; it is declared here to keep the third
// where the original finds it.
//
// Nothing in the image calls this address, or any of the six above it, or
// stores one of them in data -- the four function slots are written as
// immediates inside this body, which the cross-reference scan does not follow.
// So how the entry is entered is not visible from here; that does not change
// what it does when it is.
int BuildEntry_81a86b(void* owner, void* /*unused*/, unsigned char* plan) {
    ::nfs::audio::AudioLibraryMutex::Enter();

    if (Read<short>(plan, 0x1c) < Read<short>(plan, 0x1e)) {
        const unsigned size = Read<unsigned>(plan, 0x30);
        unsigned char* const block =
            static_cast<unsigned char*>(::nfs::audio::AudioRecordArena::Allocate(size));

        if (block != nullptr) {
            ::nfs::CodeAt<void(void*, unsigned, unsigned)>(0x00819670u)(
                block, Read<unsigned>(plan, 0x2c), size);

            unsigned char* const record = block + Read<unsigned>(plan, 0x34);
            ::nfs::StoreWord(record, 0x8, owner);
            ::nfs::StoreWord(record, 0x0, plan);
            ::nfs::StoreWord(record, 0x4, block);

            ::nfs::audio::AudioNodeList::PushFront(
                plan + 0x38, block);

            ::nfs::StoreWord(block, 0x10, Read<unsigned>(plan, 0x28));
            ::nfs::StoreWord(block, 0x14, block + 0x18);
            ::nfs::audio::AudioNodeList::PushFront(
                reinterpret_cast<void*>(NFS_AT(bss_009C1BE8)), block + 8);

            unsigned char* cursor = block + 0x18;

            if (Read<unsigned char>(plan, 0x25) != 0) {
                ::nfs::StoreWord(cursor, 0x8, CodeAddress(0x0081a80fu));
                ::nfs::StoreWord(cursor, 0xc, cursor);
                ::nfs::audio::MessageBankNodeLists::Register0c(
                    owner, cursor);
                cursor += 0x14;
            }

            for (int made = 0; made < Read<unsigned short>(plan, 0x20);
                 ++made) {
                ::nfs::StoreWord(cursor, 0x10, CodeAddress(0x0081a801u));
                ::nfs::StoreWord(cursor, 0x14, cursor);
                ::nfs::audio::MessageBankNodeLists::AddWatcher(cursor,
                                                               cursor + 8);
                cursor += 0x1c;
            }

            if (Read<unsigned char>(plan, 0x26) != 0) {
                ::nfs::StoreWord(cursor, 0x8, CodeAddress(0x0081a81bu));
                ::nfs::StoreWord(cursor, 0xc, cursor);
                ::nfs::audio::MessageBankNodeLists::Register08(
                    owner, cursor);
                cursor += 0x14u + 4u * Read<unsigned char>(cursor, 0x10);
            }

            for (int made = 0; made < Read<unsigned short>(plan, 0x22);
                 ++made) {
                ::nfs::StoreWord(cursor, 0x10, CodeAddress(0x0081a841u));
                ::nfs::StoreWord(cursor, 0x14, cursor);
                ::nfs::audio::MessageBankNodeLists::PushHandle(cursor,
                                                               cursor + 8);
                cursor += 0x1cu + 4u * Read<unsigned char>(cursor, 0x18);
            }

            StoreHalf(plan, 0x1c,
                      static_cast<short>(static_cast<unsigned short>(
                          Read<unsigned short>(plan, 0x1c) + 1u)));
        }
    }

    return ::nfs::audio::AudioLibraryMutex::Leave();
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081a86b, nfs::audio::BuildEntry_81a86b);
NFS_DIAGNOSTIC_CODE(0x0081a86b, nfs::audio::BuildEntry_81a86b);
