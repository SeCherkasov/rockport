#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/career/rival_career_flow.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/screens/feanytutorialscreen.h"
#include "game/frontend/manager/manager.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/widgets/option_scroll_screen.h"
#include "game/frontend/legacy/class_0089dd2c.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend
namespace nfs::memory {
void HeapFree(void* block);
}  // namespace nfs::memory
namespace nfs::net {
}  // namespace nfs::net
namespace nfs::sweep13 {
void* GetSingleton_79bac0();
}  // namespace nfs::sweep13


// Answer, Confirm, Construct, Destroy and others, zFe.obj.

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

}  // namespace


}  // namespace nfs::frontend

namespace nfs::sweep14 {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00537890. List-sentinel-at-+0xc, byte flag, vtable, six cleared fields
// (four dwords, two bytes), a sentinel dword (-1), and two more cleared
// bytes -- order kept exactly as the original.
void NFS_THISCALL Construct_537890(void* self) {
    auto* const obj = static_cast<::nfs::frontend::Class_0089DD2C*>(self);
    void** const node = &obj->field_c;
    node[0] = node;
    node[1] = node;
    obj->field_14 = 1;
    obj->field_0 = NFS_AT(rdata_0089DD1C, 0x10);  // vtable
    obj->field_18 = 0;
    obj->field_1c = 0;
    obj->field_20 = 0;
    obj->field_24 = 0;
    obj->field_28 = 0;
    obj->field_29 = 0;
    obj->field_3c = 0xffffffffu;
    obj->field_40 = 0;
    obj->field_2a = 0;
}

}  // namespace nfs::sweep14

namespace nfs::frontend {
// Already ours (frontend/findorfallback.cpp).
unsigned FindOrFallback(unsigned key);
}  // namespace nfs::frontend

namespace nfs::sweep18 {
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


// 0x00540CC0 (ret 8). Only the second stack argument is read. The byte at
// +0x136C is lowered on every message; -108 stops there, -5 and 0x72617465
// announce a pair of keys through 0x00598970, a non-zero anything else goes
// to 0x00513B50, and zero announces one more key when 0x0091C368 is set.
void NFS_THISCALL Answer_540cc0(void* self, unsigned /*first*/, unsigned code) {
    using AnnounceFn = void(void*, unsigned, unsigned, unsigned, unsigned,
                            unsigned, unsigned);
    At<unsigned char>(self, 0x136c) = 0;
    if (code == 0xffffff94u) {
        return;
    }
    if (code == 0xfffffffbu) {
        ::nfs::CodeAt<AnnounceFn>(0x00598970u)(
            At<void*>(self, 0x10), NFS_AT(sharedZeroSentinel), 1u, 0x417b2601u, 0x34dc1becu,
            0x34dc1becu, ::nfs::frontend::FindOrFallback(0x205b2bf8u));
        return;
    }
    if (code == 0x72617465u) {
        ::nfs::CodeAt<AnnounceFn>(0x00598970u)(
            At<void*>(self, 0x10), NFS_AT(sharedZeroSentinel), 1u, 0x417b2601u, 0xffffffffu,
            0xffffffffu, ::nfs::frontend::FindOrFallback(0xdf834843u));
        return;
    }
    if (code != 0u) {
        ::nfs::CodeAt<void(void*, unsigned)>(0x00513b50u)(At<void*>(self, 0x10), code);
        return;
    }
    if (NFS_OBJ(bss_0091C368) != 0u) {
        ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
            static_cast<const char*>(At<void*>(self, 0x10)), 0x47ff4e7cu, 0xde6eff34u, 1u);
    }
}

}  // namespace nfs::sweep18

namespace nfs::frontend {
// 0x00542940, 83 bytes. Leaves a screen: a pending package name at
// 0x0091C270 is switched to (0x00525940 on 0x0091CADC with three zeros,
// thiscall, `ret 0x10`) and cleared; otherwise, with bit 17 of +0x12C of
// the frontend database at 0x0091CF90 set, the rival flow at 0x0091CA48
// steps on (tail jump to 0x005302C0, thiscall); otherwise one screen is
// popped (0x005258B0 with 1, thiscall, `ret 0x4`). cdecl, bare `ret`.
using Switch542940Fn = void NFS_THISCALL(void* self, const char* name,
                                         unsigned first, unsigned second,
                                         unsigned third);
using Pop542940Fn = void NFS_THISCALL(void* self, int count);

void Leave_542940() {
    if (NFS_OBJ(bss_0091C270, .text[0]) != 0) {
        ::nfs::frontend::ScreenPackageStack::SwitchAs<Switch542940Fn>(
            NFS_OBJ(publishedFrontendController),
            &NFS_OBJ(bss_0091C270, .text[0]), 0u, 0u, 0u);
        NFS_OBJ(bss_0091C270, .text[0]) = 0;
        return;
    }
    if (((At<unsigned>(NFS_OBJ(bss_0091CF90, .field_00), 0x12c) >> 17) & 1u) !=
        0) {
        ::nfs::frontend::RivalCareerFlow::Advance(::nfs::frontend::RivalCareerFlow::Current());
        return;
    }
    ::nfs::frontend::ScreenPackageStack::PopAs<Pop542940Fn>(NFS_OBJ(publishedFrontendController), 1);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x005429A0, 123 bytes. Destructor: vtable 0x0089E3D0, the EA Trax second
// button refreshed (0x00517070, cdecl, ignores the manager the original
// leaves in ecx), the block at +0x40 freed to the heap (0x004655F0) and
// the slot cleared, the global 0x0091CB1C cleared and the base follows
// (0x00572360). FuncInfo 0x008D1BCC, no try blocks. Thiscall, `ret`.

void NFS_THISCALL Destroy_5429a0(void* self) {
    static_cast<FEAnyTutorialScreen*>(self)->Destroy();
}

}  // namespace nfs::frontend


namespace nfs::frontend {

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {using Clear52a600Fn = void NFS_THISCALL(void* self);

}  // namespace


}  // namespace nfs::frontend

NFS_BIND_CODE(0x00537890, nfs::sweep14::Construct_537890);
NFS_DIAGNOSTIC_CODE(0x00537890, nfs::sweep14::Construct_537890);
NFS_BIND_CODE(0x00540cc0, nfs::sweep18::Answer_540cc0);
NFS_DIAGNOSTIC_CODE(0x00540cc0, nfs::sweep18::Answer_540cc0);
NFS_BIND_CODE(0x00542940, nfs::frontend::Leave_542940);
NFS_DIAGNOSTIC_CODE(0x00542940, nfs::frontend::Leave_542940);
NFS_BIND_CODE(0x005429a0, nfs::frontend::Destroy_5429a0);
NFS_DIAGNOSTIC_CODE(0x005429a0, nfs::frontend::Destroy_5429a0);
