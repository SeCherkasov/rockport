#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/online/session_status.h"
#include "game/frontend/screens/screen_event_post.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// SetStatusBit, zFe2.obj.

namespace nfs::frontend {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00572E80, 74 bytes. Sets or clears bit N of the word at 0x0091D264.
// Clearing ands with (1 << N) ^ 0xFF, so it also drops every bit above
// the low byte (`xor eax,0xff` at 0x00572EA1). The word is stored always;
// when it changed, message 0x9757A0C0 is queued on the interface at
// 0x0091CADC (0x00516C50, thiscall, `ret 0xc`) with 0 and 0xFF. The
// callers (0x0078CE40, 0x0052414E) ignore eax. cdecl, bare `ret`.
void session_status::SetBit(int bit, unsigned char on) {
    const unsigned mask = 1u << (bit & 31);
    const unsigned old = Global<unsigned>(NFS_AT(bss_0091D264));
    const unsigned now = on != 0 ? (old | mask) : (old & (mask ^ 0xffu));
    Global<unsigned>(NFS_AT(bss_0091D264)) = now;
    if (now != old) {
        PostScreenEvent(NFS_OBJ(publishedFrontendController), reinterpret_cast<void*>(0x9757a0c0u),
                        nullptr, 0xff);
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00572e80, nfs::frontend::session_status::SetBit);
NFS_DIAGNOSTIC_CODE(0x00572e80, nfs::frontend::session_status::SetBit);
