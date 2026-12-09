#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/sim/interface_index_storage.h"
#include "game/render/scene/scene_view.h"
#include "game/frontend/screens/screen_presence.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// SingleRaceHudWanted, zFe2.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// --- 0x00595D40 ------------------------------------------------------------

// 0x00525B20 -- cdecl, one argument, `ret`, answer in al.
using BusyFn = bool (int what);

}  // namespace

// ---------------------------------------------------------------------------
// 0x00595D40 -- say whether the single-race head-up display should be up for
// the slot the caller names.
//
// cdecl, one argument, `ret`; the answer is 0 or 1 in al and every one of the
// seven ways out but the last answers 0.
//
// The slot's record is 0x70 bytes into the table at 0x009195E0. The base is
// held behind a barrier because GCC would otherwise fold it into the index
// arithmetic and the address would stop matching the original's.
//
// The record is consulted only through the ring at +0x44: an entry on it whose
// +0x0C reads 1 is asked, four bytes below itself, for a count through slot 12
// -- sixteen bits of it, and unsigned -- and any count at all puts the display
// away. The chain of null tests in front of that is the original's and is kept
// as it stands, the test of the record's own address included, which cannot
// fail for any slot that lands inside the table.
//
// The two globals in front of it are a pair: 0x0092D884 has to be set for the
// question to be asked at all, and the object at 0x0092D87C answers it through
// slot 8 twice over -- the original really does ask twice, and it is the
// second answer, asked slot 6, that decides.
//
// Past all that the page is up when nothing else objects: 0x0091CF90 must hold
// something, its +0x10 must carry the byte at +0x39, and the word at index
// slot*5 + 0x1E of that same +0x10 must be none of 2 through 6.
unsigned char SingleRaceHudWanted_595d40(int slot) {
    using AskFn = void* NFS_THISCALL(void* holder);
    using ReadyFn = unsigned char NFS_THISCALL(void* held);
    using CountFn = unsigned short NFS_THISCALL(void* item);

    const render::SceneView* const record = render::SceneViewRegistry::Get(static_cast<unsigned>(slot));

    if (Global<int>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) != 0) {
        void* const holder = At<void*>(Global<void*>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset)), 0x00);
        if (holder != nullptr) {
            void* const first = reinterpret_cast<AskFn*>(
                (*reinterpret_cast<void***>(holder))[8])(holder);
            if (first != nullptr) {
                void* const again = reinterpret_cast<AskFn*>(
                    (*reinterpret_cast<void***>(holder))[8])(holder);
                if (reinterpret_cast<ReadyFn*>(
                        (*reinterpret_cast<void***>(again))[6])(again) != 0) {
                    return 0;
                }
            }
        }
    }

    if (record != nullptr) {
        void* const first = record->firstCameraMover;
        if (first != &record->firstCameraMover && first != nullptr) {
            unsigned char* const item =
                static_cast<unsigned char*>(first) - 4;
            if (item != nullptr && At<int>(item, 0x0c) == 1) {
                if (reinterpret_cast<CountFn*>(
                        (*reinterpret_cast<void***>(item))[12])(item) > 0) {
                    return 0;
                }
            }
        }
    }

    if (::nfs::CodeAt<BusyFn>(0x00525b20u)(1) != 0) {
        return 0;
    }

    void* const owner = NFS_OBJ(bss_0091CF90, .field_00);
    if (owner == nullptr) {
        return 0;
    }
    void* const state = At<void*>(owner, 0x10);
    if (At<unsigned char>(state, 0x39) == 0) {
        return 0;
    }

    const int reading =
        reinterpret_cast<const int*>(state)[static_cast<unsigned>(slot) * 5 +
                                            0x1e];
    if (reading == 2 || reading == 3 || reading == 4 || reading == 5 ||
        reading == 6) {
        return 0;
    }

    return NameExists_516b50(NFS_OBJ(publishedFrontendController),
                            reinterpret_cast<const char*>(NFS_AT(rdata_0089FBEC)));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00595d40, nfs::frontend::SingleRaceHudWanted_595d40);
NFS_DIAGNOSTIC_CODE(0x00595d40, nfs::frontend::SingleRaceHudWanted_595d40);
