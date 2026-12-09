#include "game/frontend/engine/frontend_controller_slot.h"
#include "core/field.h"
#include "game/frontend/screens/screen_event_post.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/ol_collisiondetection.h"
#include "core/original_data/shared/objects.h"

// OL_CollisionDetection, unassigned_04.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x007ABC40, 96 bytes (OL_CollisionDetection::Act, vtable 0x008B7670
// slot 16). The two toggle messages 0x9120409E and 0xB5971BF1 flip the byte
// at +0x143 of *0x0091CF90. Every message then queues 0x92B703B5 with the
// first word and 0xFF on the front end at *0x0091CADC (0x00516C50,
// thiscall, `ret 0xc`), sets +0x2A, and calls this's slots +0x38 (with the
// message) and +0xC. Thiscall, `ret 0x8`.
using React7abc40Fn = void NFS_THISCALL(void* self, unsigned message);
using Refresh7abc40Fn = void NFS_THISCALL(void* self);

void NFS_THISCALL Act_7abc40(void* self, void* data, unsigned message) {
    auto* const collisiondetection = static_cast<::nfs::frontend::OL_CollisionDetection*>(self);
    if (message == 0x9120409eu || message == 0xb5971bf1u) {
        unsigned char* const record = Global<unsigned char*>(NFS_AT(bss_0091CF90));
        At<unsigned char>(record, 0x143) =
            At<unsigned char>(record, 0x143) == 0 ? 1 : 0;
    }
    PostScreenEvent(
        NFS_OBJ(publishedFrontendController), reinterpret_cast<void*>(0x92b703b5u),
        static_cast<const char*>(data), 0xff);
    collisiondetection->field_2a = 1;
    Slot<React7abc40Fn>(self, 0x38)(self, message);
    Slot<Refresh7abc40Fn>(self, 0xc)(self);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007abc40, nfs::frontend::Act_7abc40);
NFS_DIAGNOSTIC_CODE(0x007abc40, nfs::frontend::Act_7abc40);
