#include "core/hook.h"
#include "game/thread/cooperative_timer_storage.h"

// Optional hooks for named styles.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

void* StyleHookTable() {
    return thread::cooperative_timer_storage::State().overlap.styleHookTable;
}

// The hooks at +0x18 and +0x1C: cdecl, one word. The one at +0x1C is
// reached by a tail jump from a cdecl body whose callers pop the word
// themselves, so it cannot pop it either.
using Hook7e8930Fn = void(void* value);
using Hook7e8960Fn = int(void* value);

}  // namespace

// 0x007E8930, 39 bytes. Hands the argument to the hook at +0x18 when the
// table and the hook exist, and answers the argument either way. Cdecl,
// one word, bare `ret`.
void* Filter_7e8930(void* value) {
    void* const table = StyleHookTable();
    if (table != nullptr) {
        Hook7e8930Fn* const hook = At<Hook7e8930Fn*>(table, 0x18);
        if (hook != nullptr) {
            hook(value);
            return value;
        }
    }
    return value;
}

// 0x007E8960, 24 bytes. Tail-jumps to the hook at +0x1C when the table and
// the hook exist; otherwise answers 0 (eax is the null just tested).
// Cdecl, one word, bare `ret`.
int Notify_7e8960(void* value) {
    void* const table = StyleHookTable();
    if (table == nullptr) {
        return 0;
    }
    Hook7e8960Fn* const hook = At<Hook7e8960Fn*>(table, 0x1c);
    if (hook == nullptr) {
        return 0;
    }
    return hook(value);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007e8930, nfs::frontend::Filter_7e8930);
NFS_DIAGNOSTIC_CODE(0x007e8930, nfs::frontend::Filter_7e8930);
NFS_BIND_CODE(0x007e8960, nfs::frontend::Notify_7e8960);
NFS_DIAGNOSTIC_CODE(0x007e8960, nfs::frontend::Notify_7e8960);
