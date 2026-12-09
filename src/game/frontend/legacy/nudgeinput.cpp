#include "game/frontend/original_data/window_and_text_slots.h"
#include "platform/input.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// NudgeInput, zPlatform.obj.

namespace nfs::frontend {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The 0x1C-byte INPUT record SendInput reads: a mouse event with only the
// flags word (MOUSEEVENTF_MOVE) set.
struct Input6c2150 {
    unsigned kind;
    int dx;
    int dy;
    unsigned data;
    unsigned flags;
    unsigned time;
    unsigned extra;
};
static_assert(sizeof(Input6c2150) == 0x1c, "INPUT is 0x1C bytes");

}  // namespace

// 0x006C2150, 73 bytes. Keeps the screen saver away: with the flag byte
// 0x00982C40 and the word 0x00982BEC both set, one zero-length mouse move
// goes through SendInput (import slot 0x0089037C, stdcall). Cdecl, `ret`;
// answers SendInput's answer, else 0.
using Send6c2150Fn = unsigned NFS_STDCALL(unsigned count, void* inputs,
                                          int size);

unsigned NudgeInput_6c2150() {
    if (Global<unsigned char>(NFS_AT(bss_00982C40)) == 0 ||
        NFS_OBJ(frontendWindowActive) == 0) {
        return 0;
    }
    Input6c2150 input;
    input.kind = 0u;
    input.dx = 0;
    input.dy = 0;
    input.data = 0u;
    input.time = 0u;
    input.extra = 0u;
    input.flags = 1u;
    return ::nfs::platform::input::SendEvents(1u, &input, 0x1c);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x006c2150, nfs::frontend::NudgeInput_6c2150);
NFS_DIAGNOSTIC_CODE(0x006c2150, nfs::frontend::NudgeInput_6c2150);
