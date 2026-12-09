#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/timeextension.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl



// TimeExtension, zFe2.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x0057BAF0, 74 bytes. TimeExtension::RequestTimeExtensionMessage: the
// argument's slot 0x20 (thiscall, no words) gives an object whose list at
// +0x4 is searched for the interface keyed 0x005650B0 (0x005D59F0,
// thiscall, `ret 0x4`); a found one whose slot 0xC answers true (byte) is
// told 0xE1C034FC through its slot 0x8 (thiscall, one word). Then the
// second argument goes to this+0x10 and zero to this+0x14 (+0x40 and +0x44
// of the object). Thiscall, `ret 0x8`.
using Object57baf0Fn = void* NFS_THISCALL(void* self);
using Find57baf0Fn = void* NFS_THISCALL(void* self, unsigned key);
using Ready57baf0Fn = unsigned char NFS_THISCALL(void* self);
using Tell57baf0Fn = void NFS_THISCALL(void* self, unsigned message);

void NFS_THISCALL RequestTimeExtension_57baf0(void* self, void* owner,
                                              unsigned value) {
    // this is +0x30 into the object: the secondary table 0x008A2470 sits
    // there (constructor 0x005A0060).
    auto* const timeextension = reinterpret_cast<::nfs::frontend::TimeExtension*>(
        static_cast<unsigned char*>(self) - 0x30);
    void* const object = Slot<Object57baf0Fn>(owner, 0x20)(owner);
    void* const target = ::nfs::Named<Find57baf0Fn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(object, 0x4), CodeAddress(0x005650b0u));
    if (target != nullptr && Slot<Ready57baf0Fn>(target, 0xc)(target) != 0) {
        Slot<Tell57baf0Fn>(target, 0x8)(target, 0xe1c034fcu);
    }
    At<unsigned>(timeextension, 0x40) = value;
    timeextension->field_44 = 0u;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0057baf0, nfs::frontend::RequestTimeExtension_57baf0);
NFS_DIAGNOSTIC_CODE(0x0057baf0, nfs::frontend::RequestTimeExtension_57baf0);
