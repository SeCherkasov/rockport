#include "game/sim/cinematic_storage.h"
#include "game/camera/controllers/camera_frame_state.h"
#include "game/sim/interface_index_storage.h"
#include "game/race/status/race_publication.h"
#include "game/camera/controllers/camera_registry.h"
#include "game/camera/controllers/ice_manager.h"
#include "game/camera/controllers/cameraai_director.h"
#include "game/camera/actions/cd_action_drive.h"
#include "game/race/parameters/race_parameters.h"
#include "game/world/collision/world_connection_reference.h"
#include "game/message/queues/actionqueue.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/message/events/hermes_handler.h"
#include "game/camera/legacy/cdactionshowcase.h"
#include "game/camera/controllers/cubiccameramover.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/camera/controllers/ice_manager_storage.h"

#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::camera {
void NFS_THISCALL Destroy_470a10(void* self);
}  // namespace nfs::camera
namespace nfs::message {
void NFS_THISCALL Destroy_6466b0(void* self);
}  // namespace nfs::message
namespace nfs::race {
long double NFS_THISCALL Clock_5e3060(void* self);
}  // namespace nfs::race
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl
namespace nfs::world {
void* NFS_THISCALL Construct_4856e0(void* self, void* params, void* target);
}  // namespace nfs::world



namespace nfs::camera {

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

// 0x00471BF0, 147 bytes. Maybe switches to the pursuit camera for
// `vehicle`: gives up when the word 0x008EE348 is positive, when
// 0x00469E30 (cdecl, `al`) answers 0, or when 0x009885C8 is set. With race
// parameters at [0x0091E000]+0x1968 it also gives up on a pursuit race
// (0x005FBE70, thiscall, `al`) or when 0x005E3060 (thiscall on
// [0x0091E000], answer in st(0)) is below ds:0x89096C (`fcomp`, `test
// ah,0x5`, `jnp` to the exit: only an ordered "less" leaves). Then, unless
// the vehicle's slot +0x30 answers 1, its slot +0x4 owner's slot +0x70
// key finds a director (0x00471A70), and with the byte 0x00911055 clear
// the director is started by a tail jump to 0x00469EC0 (thiscall, bare
// `ret`). Cdecl, bare `ret`.
using Maybe471bf0ReadyFn = bool();
using Maybe471bf0HeatFn = long double NFS_THISCALL(void* race);
using Maybe471bf0StateFn = int NFS_THISCALL(void* vehicle);
using Maybe471bf0OwnerFn = void* NFS_THISCALL(void* vehicle);
using Maybe471bf0KeyFn = int NFS_THISCALL(void* owner);

void MaybeDoPursuitCam_471bf0(void* vehicle) {
    if (NFS_OBJ(iceManagerStorage, .field_28) > 0) {
        return;
    }
    if (!::nfs::CodeAt<Maybe471bf0ReadyFn>(0x00469e30u)()) {
        return;
    }
    if (Global<int>(::nfs::sim::CinematicDirectorAddress()) != 0) {
        return;
    }
    void* const parameters = At<void*>(Global<void*>(::nfs::race::PublishedRaceStatus::Address()), 0x1968);
    if (parameters != nullptr) {
        if ((reinterpret_cast<const ::nfs::race::RaceParameters*>(parameters)->ReadFlag(0x2b1f54f6u, 7u) != 0)) {
            return;
        }
        const long double heat = ::nfs::Named<Maybe471bf0HeatFn>(&::nfs::race::Clock_5e3060)(Global<void*>(::nfs::race::PublishedRaceStatus::Address()));
        if (heat < NFS_OBJ(sharedUnitAndBaseInterface, .unity)) {
            return;
        }
    }
    if (Slot<Maybe471bf0StateFn>(vehicle, 0x30)(vehicle) == 1) {
        return;
    }
    void* const owner = Slot<Maybe471bf0OwnerFn>(vehicle, 0x4)(vehicle);
    if (owner == nullptr) {
        return;
    }
    const int key = Slot<Maybe471bf0KeyFn>(owner, 0x70)(owner);
    void* const director =
        CameraRegistry::FindForTargetEntry(key);
    if (director == nullptr) {
        return;
    }
    if (::nfs::camera::CurrentDriveCameraState().secondaryBlendActive != 0) {
        return;
    }
    ResetCameraDirectorMomentStream(static_cast<CameraAI_Director*>(director));
}

// 0x00473860, 211 bytes. Destructor: restores the vtables 0x00894C54 and
// 0x00894C38 (at +0x18), detaches +0x38 and +0x40 from the attachments at
// +0x3C (0x006FC060, thiscall, `ret 0x4`) when set, deletes +0x20 through
// its slot +0x4 with 1, tears down +0x24 (0x0046A660, thiscall) and frees
// it (0x00652B00, cdecl), deletes +0x3C through its slot +0x0 with 1,
// releases the reference +0x28 (0x007831E0), sets +0x18 to 0x00890970 and
// removes it from the list at +0x1C (0x005D5A50, thiscall, `ret 0x4`),
// then sets 0x00894BAC and destroys the list +0x4 (0x005D59E0). Thiscall,
// bare `ret`.
using Destroy473860DetachFn = void NFS_THISCALL(void* attachments,
                                                void* item);
using Destroy473860DeleteFn = void NFS_THISCALL(void* object, int flags);
using Destroy473860TearFn = void NFS_THISCALL(void* object);
// 0x005D59E0 answers in eax; the named seats drop it.
using Tear5d59e0Fn = void* NFS_THISCALL(void* object);
using Destroy473860FreeFn = void* (void* block);
using Destroy473860RemoveFn = void NFS_THISCALL(void* list, void* item);

void NFS_THISCALL Destroy_473860(void* self) {
    static_cast<CDActionShowcase*>(self)->Destroy();
}

// 0x00474560, 117 bytes. Walks the vector 0x0092D87C (count 0x0092D884,
// read again each step) for the first object whose slot +0x2C (thiscall)
// answers `id`; its slot +0x4 owner, the owner's list +0x4 searched for
// the interface 0x004037E0 (0x005D59F0, thiscall, `ret 0x4`), and that
// interface's slot +0x28 (`al`) give the answer. Any miss after the match
// answers false. Cdecl, bare `ret`, answer in `al`.
using Test474560IdFn = int NFS_THISCALL(void* object);
using Test474560OwnerFn = void* NFS_THISCALL(void* object);
using Test474560FindFn = void* NFS_THISCALL(void* list, unsigned key);
using Test474560FlagFn = bool NFS_THISCALL(void* object);

bool TestById_474560(int id) {
    for (void** object = Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset));
         object != Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset)) + Global<int>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset));
         ++object) {
        void* const candidate = *object;
        if (Slot<Test474560IdFn>(candidate, 0x2c)(candidate) != id) {
            continue;
        }
        void* const owner = Slot<Test474560OwnerFn>(candidate, 0x4)(candidate);
        if (owner == nullptr) {
            return false;
        }
        void* const found = ::nfs::Named<Test474560FindFn>(&::nfs::stl::SortedFindValue8)(
            At<void*>(owner, 0x4), CodeAddress(0x004037e0u));
        if (found == nullptr) {
            return false;
        }
        return Slot<Test474560FlagFn>(found, 0x28)(found);
    }
    return false;
}

// 0x00481030, 284 bytes. Destructor: vtables 0x00895150, 0x00895134
// (+0x18), 0x00895130 (+0x20), 0x00895128 (+0x24); destroys the Hermes
// handler +0x78 (0x00664CC0, cdecl) when set, detaches +0x44 and +0x4C
// from the attachments +0x48 (0x006FC060, `ret 0x4`), deletes +0x2C and
// +0x28 through their slot +0x4 with 1, tears down and frees +0x30
// (0x0046A660, 0x00652B00), deletes +0x48 through its slot +0x0 with 1,
// runs 0x006F8180 (cdecl) on +0x20, releases the reference +0x34
// (0x007831E0), sets +0x24 to 0x00895120 and runs 0x0047BDD0 on +0x28,
// sets +0x18 to 0x00890970 and removes it from the list +0x1C
// (0x005D5A50), then sets 0x00894BAC and destroys the list +0x4
// (0x005D59E0). Thiscall, bare `ret`.
using Destroy481030FreeFn = void* (void* block);
using Destroy481030UnlinkFn = void(void* member);

void NFS_THISCALL Destroy_481030(void* self) { CDActionDrive::Destroy(static_cast<CDActionDrive*>(self)); }

// 0x00485EE0, 223 bytes. Factory registered at 0x00884E40: finds the
// first object in the vector 0x0092D87C whose slot +0x2C answers the word
// +0x8 of `params`; 0 without one. The object must answer its slot +0x14,
// have a slot +0x4 owner whose slot +0x70 answers nonzero, and either the
// ICE manager (0x00483D30 on 0x008EE320, thiscall, `al`) chooses a track
// or the byte 0x0091103A is set. Then 0x2F0 bytes from gFastMem
// (0x005D29D0) are built by 0x004856E0 (thiscall, `ret 0x8`: params,
// object; answers `this`). Cdecl, bare `ret`; 0 on any miss.
using Create485ee0IdFn = int NFS_THISCALL(void* object);
using Create485ee0ReadyFn = int NFS_THISCALL(void* object);
using Create485ee0OwnerFn = void* NFS_THISCALL(void* object);
using Create485ee0KeyFn = int NFS_THISCALL(void* owner);
using Create485ee0TrackFn = unsigned NFS_THISCALL(void* manager);
using Create485ee0BuildFn = void* NFS_THISCALL(void* self, void* params,
                                               void* object);

void* Create_485ee0(void* params) {
    for (void** cursor = Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset));
         cursor != Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset)) + Global<int>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset));
         ++cursor) {
        void* const object = *cursor;
        const int id = At<int>(params, 0x8);
        if (Slot<Create485ee0IdFn>(object, 0x2c)(object) != id) {
            continue;
        }
        if (Slot<Create485ee0ReadyFn>(object, 0x14)(object) == 0) {
            return nullptr;
        }
        void* const owner = Slot<Create485ee0OwnerFn>(object, 0x4)(object);
        if (owner == nullptr) {
            return nullptr;
        }
        if (Slot<Create485ee0KeyFn>(owner, 0x70)(owner) == 0) {
            return nullptr;
        }
        if (!::nfs::Named<Create485ee0TrackFn>(&::nfs::world::ChooseCameraPlaybackTrack_483d30)(
                reinterpret_cast<void*>(NFS_AT(iceManagerStorage))) &&
            Global<unsigned char>(NFS_AT(bss_0091103A)) == 0) {
            return nullptr;
        }
        void* const block = ::nfs::memory::FastMemAlloc(
            ::nfs::memory::kFastMem, 0x2f0u, nullptr);
        if (block == nullptr) {
            return nullptr;
        }
        return ::nfs::Named<Create485ee0BuildFn>(&::nfs::world::Construct_4856e0)(block, params,
                                                              object);
    }
    return nullptr;
}

}  // namespace nfs::camera

NFS_BIND_CODE(0x00471bf0, nfs::camera::MaybeDoPursuitCam_471bf0);
NFS_DIAGNOSTIC_CODE(0x00471bf0, nfs::camera::MaybeDoPursuitCam_471bf0);
NFS_BIND_CODE(0x00473860, nfs::camera::Destroy_473860);
NFS_DIAGNOSTIC_CODE(0x00473860, nfs::camera::Destroy_473860);
NFS_BIND_CODE(0x00474560, nfs::camera::TestById_474560);
NFS_DIAGNOSTIC_CODE(0x00474560, nfs::camera::TestById_474560);
NFS_BIND_CODE(0x00481030, nfs::camera::Destroy_481030);
NFS_DIAGNOSTIC_CODE(0x00481030, nfs::camera::Destroy_481030);
NFS_BIND_CODE(0x00485ee0, nfs::camera::Create_485ee0);
NFS_DIAGNOSTIC_CODE(0x00485ee0, nfs::camera::Create_485ee0);
