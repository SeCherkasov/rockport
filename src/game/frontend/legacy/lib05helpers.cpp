#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/widgets/heat_level_meter.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
unsigned NFS_THISCALL BrandHash_7a6fd0(void* self, void* record);
unsigned char AnySet_576470(unsigned code);
}  // namespace nfs::frontend
namespace nfs::sweep37 {
}  // namespace nfs::sweep37



// Bodies of EA library unit 05 that have no file of their own yet.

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

namespace {// 0x00516C90 cFEng::QueuePackageMessage -- thiscall, `ret 0xc`.
}  // namespace

namespace {
// 0x0056ECF0 FEPlayerCarDB::GetCarByIndex -- thiscall, `ret 0x4`.
using CarAt7b3c00Fn = unsigned* NFS_THISCALL(void* self, int index);
// 0x0051E1A0 Attrib::Gen::frontend::frontend -- thiscall, `ret 0xc`.
using Frontend7b3c00Fn = void NFS_THISCALL(void* self, unsigned key,
                                           int second, int third);
// 0x0045A430 Attrib::Instance::~Instance -- thiscall, bare `ret`.
// 0x00576470 -- cdecl, one stack word.
using AnySet7b3c00Fn = unsigned char(unsigned code);
}  // namespace

// 0x007B3C00, 196 bytes. With `code` zero: scans the 200 player cars of
// [0x0091CF90]+0x10 + 0x414 (0x0056ECF0; skips null and handle -1) and
// checks whether any one's frontend attributes (+0x59 of the layout +0x8)
// match the byte +0xB0 of [0x0091CF90]+0x10; with `code` non-zero asks
// 0x00576470 instead. On a hit queues `message` for the package +0x10.
// thiscall, `ret 0x8`.
void NFS_THISCALL Check_7b3c00(void* self, unsigned code, unsigned message) {
    if (code == 0) {
        void* const cars =
            At<unsigned char*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10) + 0x414;
        bool found = false;
        for (int i = 0; i < 0xc8; ++i) {
            unsigned* const car =
                ::nfs::CodeAt<CarAt7b3c00Fn>(0x0056ecf0u)(cars, i);
            if (car == nullptr || car[0] == 0xffffffffu) {
                continue;
            }
            unsigned instance[5];
            ::nfs::CodeAt<Frontend7b3c00Fn>(0x0051e1a0u)(instance, car[1], 0,
                                                         0);
            void* const layout = reinterpret_cast<void*>(instance[2]);
            found |= At<unsigned char>(layout, 0x59) ==
                     At<unsigned char>(
                         At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10), 0xb0);
            ::nfs::attrib::HandleRelease(
      reinterpret_cast<::nfs::attrib::CollectionHandle*>(instance));
        }
        if (!found) {
            return;
        }
    } else if (::nfs::Named<AnySet7b3c00Fn>(&::nfs::frontend::AnySet_576470)(code) == 0) {
        return;
    }
    ScreenEventQueue::QueueWithDefaultCommand(
        reinterpret_cast<const ScreenPackageStack*>(NFS_OBJ(publishedFrontendController)), message,
        reinterpret_cast<const char*>(static_cast<int>(At<unsigned>(self, 0x10))), 0);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

namespace {// 0x007AFF10 -- thiscall, `ret 0x18`; floats passed as their bit patterns.
// Slot +0x28 of the stat meters -- thiscall, eight stack words (callee
// pops: no cleanup follows the calls at 0x007B4DC2..0x007B4E16).
using Meter7b4d70Fn = void NFS_THISCALL(void* self, void* package,
                                        const char* name, unsigned first,
                                        unsigned second, unsigned third,
                                        unsigned fourth, unsigned fifth,
                                        unsigned sixth);
}  // namespace

// 0x007B4D70, 171 bytes. Binds the heat bar +0x88 (0x007AFF10 with
// 0x00890978, 1.0, 5.0, 1.0, 1.0) and the three stat meters +0xD8, +0x11C,
// +0x160 ("ACCELERATION", "TOPSPEED", "HANDLING"; slot +0x28 with 0, 1.0,
// 0, 0, 0, 160.0) to the package +0x10. thiscall, bare `ret`.
void NFS_THISCALL Bind_7b4d70(void* self) {
    unsigned char* const base = static_cast<unsigned char*>(self);
    reinterpret_cast<HeatLevelMeter*>(base + 0x88)->Bind(
        static_cast<const char*>(At<void*>(self, 0x10)), 1.0f, 5.0f, 1.0f, 1.0f);
    void* meter = base + 0xd8;
    Slot<Meter7b4d70Fn>(meter, 0x28)(
        meter, At<void*>(self, 0x10),
        reinterpret_cast<const char*>(NFS_AT(rdata_0089B310)), 0, 0x3f800000u, 0, 0, 0,
        0x43200000u);
    meter = base + 0x11c;
    Slot<Meter7b4d70Fn>(meter, 0x28)(
        meter, At<void*>(self, 0x10),
        reinterpret_cast<const char*>(NFS_AT(rdata_0089B304)), 0, 0x3f800000u, 0, 0, 0,
        0x43200000u);
    meter = base + 0x160;
    Slot<Meter7b4d70Fn>(meter, 0x28)(
        meter, At<void*>(self, 0x10),
        reinterpret_cast<const char*>(NFS_AT(rdata_0089B2F8)), 0, 0x3f800000u, 0, 0, 0,
        0x43200000u);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007b3c00, nfs::frontend::Check_7b3c00);
NFS_DIAGNOSTIC_CODE(0x007b3c00, nfs::frontend::Check_7b3c00);
NFS_BIND_CODE(0x007b4d70, nfs::frontend::Bind_7b4d70);
NFS_DIAGNOSTIC_CODE(0x007b4d70, nfs::frontend::Bind_7b4d70);
