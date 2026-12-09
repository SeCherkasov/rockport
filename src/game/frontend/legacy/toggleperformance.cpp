#include "game/frontend/engine/frontend_controller_slot.h"
#include "core/field.h"
#include "game/frontend/screens/screen_event_post.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// ToggleNitrous, TogglePerformance, EA library unit 04.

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

// 0x007ABD00 / 0x007ABDC0, 96 bytes each: slots 31 and 46 of 0x008B7670,
// twins that differ only in the flag byte of [0x0091CF90] they flip (+0x15F
// and +0x142). On the keys 0x9120409E and 0xB5971BF1 the byte becomes
// `sete` of itself; then 0x92B703B5 is queued to the target through
// 0x00516C50 (thiscall on [0x0091CADC], `ret 0xc`, priority 0xFF), +0x2A is
// raised, slot +0x38 is called with the key (`ret 0x4`) and slot +0xC with
// nothing. Thiscall, `ret 0x8`: the target is the first word, the key the
// second (`mov edi,[esp+0x10]` after two pushes).
using Toggle7abd00KeyFn = void NFS_THISCALL(void* self, unsigned key);
using Toggle7abd00PlainFn = void NFS_THISCALL(void* self);

inline void ToggleOption7abd00(void* self, void* target, unsigned key,
                               unsigned offset) {
    if (key == 0x9120409eu || key == 0xb5971bf1u) {
        void* const settings = NFS_OBJ(bss_0091CF90, .field_00);
        At<unsigned char>(settings, offset) =
            At<unsigned char>(settings, offset) == 0 ? 1 : 0;
    }
    PostScreenEvent(
        NFS_OBJ(publishedFrontendController), reinterpret_cast<void*>(0x92b703b5u),
        static_cast<const char*>(target), 0xff);
    At<unsigned char>(self, 0x2a) = 1;
    (*Slot<Toggle7abd00KeyFn>(self, 0x38))(self, key);
    (*Slot<Toggle7abd00PlainFn>(self, 0xc))(self);
}

void NFS_THISCALL TogglePerformance_7abd00(void* self, void* target,
                                           unsigned key) {
    ToggleOption7abd00(self, target, key, 0x15f);
}

void NFS_THISCALL ToggleNitrous_7abdc0(void* self, void* target,
                                       unsigned key) {
    ToggleOption7abd00(self, target, key, 0x142);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007abd00, nfs::frontend::TogglePerformance_7abd00);
NFS_DIAGNOSTIC_CODE(0x007abd00, nfs::frontend::TogglePerformance_7abd00);
NFS_BIND_CODE(0x007abdc0, nfs::frontend::ToggleNitrous_7abdc0);
NFS_DIAGNOSTIC_CODE(0x007abdc0, nfs::frontend::ToggleNitrous_7abdc0);
