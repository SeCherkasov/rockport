#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/lua/runtime/interpreter_memory_callbacks.h"

// Releasing one fixed-size 0x58-byte Lua object through the allocator cell
// at 0x0091E0E4, the way dead/freestringhash.cpp releases its array.

namespace nfs::lua {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00613A40, 35 bytes. The block arrives in eax and the state in ecx. A
// null block does nothing. Otherwise the block goes to the release function
// held in the cell 0x0091E0E4 (`call DWORD PTR ds:0x91e0e4`, four words,
// caller-cleaned) as (state, block, 0x58, 3), and when the state is not
// null the byte counter of its globals (+0x10, then +0x24) drops by 0x58.
// cdecl, bare `ret`; no caller in the image.
void FreeBody_613a40(void* block, void* state) {
    if (block == nullptr) {
        return;
    }
    InterpreterMemoryCallbacks::CurrentRelease()(static_cast<ValueStack*>(state), block, 0x58, 3);
    if (state != nullptr) {
        At<unsigned>(At<void*>(state, 0x10), 0x24) -= 0x58u;
    }
}

NFS_TAKE_EAX_ECX_CDECL_R(0, void, Free_613a40,
                         ([[maybe_unused]] void* block,
                          [[maybe_unused]] void* state),
                         FreeBody_613a40)

}  // namespace nfs::lua

NFS_BIND_CODE(0x00613a40, nfs::lua::Free_613a40);
NFS_DIAGNOSTIC_CODE(0x00613a40, nfs::lua::Free_613a40);
