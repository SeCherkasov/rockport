#include "game/runtime/flow/manager.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// A test of the game-flow state word at 0x00925E90 (written by
// init/gameflow.cpp, read across render/ and init/). No reference to the
// body is left in the image; placed with the word it reads.

namespace nfs::init {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x004FBF70, 15 bytes. Answers 1 when the state is 3, else 0, all of eax
// (`xor eax,eax; cmp; sete al`). Cdecl, bare `ret`.
unsigned IsState3_4fbf70() {
    return NFS_OBJ(publishedGameFlow, .state) == 3 ? 1u : 0u;
}

}  // namespace nfs::init

NFS_BIND_CODE(0x004fbf70, nfs::init::IsState3_4fbf70);
NFS_DIAGNOSTIC_CODE(0x004fbf70, nfs::init::IsState3_4fbf70);
