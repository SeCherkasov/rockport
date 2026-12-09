// 0x005724D0 -- turns a message hash into a small index and relays it.
// thiscall, `ret 0x10`: four stack arguments, of which the body reads only
// the first (`mov eax,[esp+0x4]` at 0x005724D0, before the single `push`).
// The other three are the broadcast's own payload and are passed through
// untouched by the caller chain 0x00516560 -> 0x00585700 -> here.
//
// The body is one MSVC binary-search switch: 143 message hashes map to 102
// distinct indices between 0x00 and 0x9F, and anything else keeps the
// `or edx,0xffffffff` the prologue puts in edx. Three shapes of comparison
// build that tree and all three are read out of the disassembly, not
// guessed:
//
//   * the usual `cmp eax,H; je <block>` pairs;
//   * one closed range at 0x005728A0 -- `cmp eax,0x610fb233; jae 0x572937`
//     under `cmp eax,0x610fb238; ja` -- so the six hashes 0x610FB233 through
//     0x610FB238 all answer 0x07;
//   * one subtraction chain at 0x00572906 (`mov esi,eax; sub esi,0x5a0fdf7c;
//     je; dec esi; je; sub esi,0x282ab45; jne`), which is how MSVC wrote the
//     three neighbours 0x5A0FDF7C, 0x5A0FDF7D and 0x5C928AC2.
//
// The table below was produced by running the original's own comparison tree
// over every immediate it mentions and its neighbourhood, so the pairs are
// the tree's answers rather than a reading of it.
//
// The tail is the same on every path: the index and the message go to slot 2
// of the object's real vtable (`mov esi,[ecx]; call [esi+0x8]` -- two stack
// arguments, `this` in ecx), and an answer other than -1 is handed to
// 0x004AE8F0 on the object at 0x00911FA8, which is itself a two-way
// dispatcher keyed by the same index (below 0x17 through [this+0x5c], below
// 0xA0 through [this+0x58] with 0x17 taken off).

#include "game/frontend/messages/indexed_message.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// A real vtable: the table is read out of the object, so the object itself
// rides in ecx.
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

using SelectFn = int NFS_THISCALL(void* self, unsigned message, int index);
using ReportFn = void NFS_THISCALL(void* self, int index);

}  // namespace

void NFS_THISCALL RelayIndexedMessage_5724d0(void* self, unsigned message,
                                             unsigned, unsigned, unsigned) {
    const int index = ResolveIndexedMessage(message);

    const int chosen = Slot<SelectFn>(self, 0x8)(self, message, index);
    if (chosen == -1) return;

    ::nfs::CodeAt<ReportFn>(0x004ae8f0u)(Global<void*>(NFS_AT(bss_00911FA8)),
                                             chosen);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005724d0, nfs::frontend::RelayIndexedMessage_5724d0);
NFS_DIAGNOSTIC_CODE(0x005724d0, nfs::frontend::RelayIndexedMessage_5724d0);
