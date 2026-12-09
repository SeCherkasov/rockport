#include "game/frontend/engine/frontend_controller_slot.h"
#include "core/field.h"
#include "game/frontend/screens/screen_event_post.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// The completion callback that Ask_7b4c50 (net/personarecord2.cpp) posts
// with the persona request (0x00799C10); belongs next to that file.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace


// 0x007A3350, 53 bytes. Unless the screen's byte +0x140 is set, the
// request's +0xC goes to the screen's +0x138 and message 0x4EBED0A1 is
// queued on the cFEng at 0x0091CADC for the package named at the
// screen's +0x10 with 0xFF. Cdecl, two stack words (request, screen).
void PersonaDone_7a3350(void* request, void* screen) {
    if (At<unsigned char>(screen, 0x140) != 0) {
        return;
    }
    At<unsigned>(screen, 0x138) = At<unsigned>(request, 0xc);
    ::nfs::frontend::PostScreenEvent(
        NFS_OBJ(publishedFrontendController), reinterpret_cast<void*>(0x4ebed0a1u),
        static_cast<const char*>(At<void*>(screen, 0x10)), 0xff);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007a3350, nfs::net::PersonaDone_7a3350);
NFS_DIAGNOSTIC_CODE(0x007a3350, nfs::net::PersonaDone_7a3350);
