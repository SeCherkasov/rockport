#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/time/published_clock_ticks.h"
#include "core/field.h"
#include "game/frontend/screens/screen_stack.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/camera/controllers/ice_manager_storage.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
bool NFS_THISCALL NameExists_516b50(void* self, const char* name);
void* NFS_THISCALL LiftFileToFront_585820(void* self, const char* path);
}  // namespace nfs::frontend



// SummonChyron, zFe2.obj.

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

inline const char* ImageText(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

}  // namespace

// 0x00595ED0, 165 bytes. Summons the EA Trax chyron unless 0x8EE348 is
// above zero: three non-null strings replace the chyron lines at 0x8F3C48,
// 0x8F3C4C and 0x8F3C50; "EA_Trax.fng" is popped when pushed (0x516b50,
// 0x5169b0) and pushed anew with 0x68 (0x516990) when it is not, all on
// [0x91cadc]; the package data (0x585820 on [0x91d21c]) gets 0x925B14 in
// word +0x2C of its object +0x1C. Cdecl, three stack words, bare ret.
void SummonChyron_595ed0(unsigned artist, unsigned title, unsigned album) {
    using PushedFn = bool NFS_THISCALL(void*, const char*);
    using DataFn = void* NFS_THISCALL(void*, const char*);
    if (NFS_OBJ(iceManagerStorage, .field_28) > 0) {
        return;
    }
    if (artist != 0 && title != 0 && album != 0) {
        Global<unsigned>(NFS_AT(data_008F3C48)) = artist;
        Global<unsigned>(NFS_AT(data_008F3C4C)) = title;
        Global<unsigned>(NFS_AT(data_008F3C50)) = album;
    }
    const char* const trax = ImageText(NFS_AT(rdata_00897414));
    if (::nfs::Named<PushedFn>(&::nfs::frontend::NameExists_516b50)(NFS_OBJ(publishedFrontendController), trax)) {
        ScreenPackageStack::Current()->PopUncontrolledPackage(trax);
    }
    if (!::nfs::Named<PushedFn>(&::nfs::frontend::NameExists_516b50)(NFS_OBJ(publishedFrontendController), trax)) {
        ScreenPackageStack::Current()->PushUncontrolledPackage(trax, 0x68);
    }
    void* const data =
        ::nfs::Named<DataFn>(&::nfs::frontend::LiftFileToFront_585820)(NFS_OBJ(bss_0091D21C), trax);
    if (data == nullptr) {
        return;
    }
    void* const object = At<void*>(data, 0x1c);
    if (object != nullptr) {
        At<unsigned>(object, 0x2c) = Global<unsigned>(NFS_AT(publishedWallClockTicks));
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00595ed0, nfs::frontend::SummonChyron_595ed0);
NFS_DIAGNOSTIC_CODE(0x00595ed0, nfs::frontend::SummonChyron_595ed0);
