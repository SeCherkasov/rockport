#include "game/sim/cinematic_storage.h"
#include "game/world/spatial/spacenode.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/world/roads/trackstreamer.h"
#include "game/world/legacy/visiblesectionmanager.h"
#include "game/world/collision/wcollisionpack.h"
#include "game/world/streaming/track_streamer_game_state.h"
#include "game/attrib/collections/ugroup.h"
#include "game/world/scenery/tree_cull.h"
#include "platform/fixed_task_pool.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/world/roads/roadspline.h"
#include "game/render/legacy/defragfixer.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void* Identity_4450c0(void* matrix);;
using Identity_4450c0Fn = void*(void* matrix);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void* NFS_THISCALL UnpackShortRowsToMatrix(const void* self, void* result);
}  // namespace nfs::math
namespace nfs::sweep06 {
void Shuffle_45ecf0(void* a, void* b, void* c);
}  // namespace nfs::sweep06
namespace nfs::world {
void NFS_THISCALL ScenerySectionHeader_TreeCull(void* self, void* listener);
}  // namespace nfs::world



namespace nfs::world {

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

namespace {

// 0x006BEEB0: thiscall, `ret 0x4`, fills the rows of a matrix.
using Rows728850Fn = void* NFS_THISCALL(const void* self, void* result);
// 0x004450C0: cdecl, one word, writes an identity matrix.
// 0x0045ECF0 bMulMatrix: cdecl, three words, passed on in that order.
using Multiply728850Fn = void(void* first, void* second, void* third);
// 0x00722C40: thiscall, `ret 0x4`.
using Place728850Fn = void NFS_THISCALL(void* self, void* matrix);

}  // namespace

// 0x00728850, 208 bytes. SceneryOverrideInfo::AssignOverrides (name from
// the reference map). The group entry is the 64-byte record indexed by the
// signed halfword +0x02 in the table at [arg+0x20]. When its flags +0x18
// have 0x800000 set and differ from the halfword +0x04 in bit 0x400, its
// matrix is rebuilt: rows from 0x006BEEB0, row 3 set to (0,0,0,1), times a
// matrix that is identity with -1.0 at word 0 (0x007288CE: four words are
// pushed by then, so [esp+0x60] is the start of the matrix at [esp+0x54]
// taken one push earlier), a mirror in x; and row 3 then
// the position +0x20..+0x28 with 1.0, handed to 0x00722C40. Both floats
// and the position go as words (`mov`). Last the low half of +0x18 becomes
// the halfword +0x04. Frame aligned to 16. thiscall, `ret 0x4`.
unsigned long long NFS_THISCALL AssignOverrides_728850(void* self, void* scenery) {
    unsigned char* const entry =
        At<unsigned char*>(scenery, 0x20u) +
        static_cast<int>(At<short>(self, 0x2u)) * 0x40;
    const unsigned flags = At<unsigned>(entry, 0x18u);
    if ((flags & 0x800000u) != 0 &&
        ((At<unsigned short>(self, 0x4u) ^ flags) & 0x400u) != 0) {
        alignas(16) unsigned matrix[16];
        alignas(16) unsigned flip[16];
        ::nfs::Named<Rows728850Fn>(&::nfs::math::UnpackShortRowsToMatrix)(entry, matrix);
        matrix[12] = 0;
        matrix[13] = 0;
        matrix[14] = 0;
        matrix[15] = 0x3f800000u;
        ::nfs::Named<::nfs::math::Identity_4450c0Fn>(&::nfs::math::Identity_4450c0)(flip);
        flip[0] = 0xbf800000u;
        ::nfs::Named<Multiply728850Fn>(&::nfs::sweep06::Shuffle_45ecf0)(matrix, matrix, flip);
        matrix[12] = At<unsigned>(entry, 0x20u);
        matrix[13] = At<unsigned>(entry, 0x24u);
        matrix[14] = At<unsigned>(entry, 0x28u);
        matrix[15] = 0x3f800000u;
        ::nfs::CodeAt<Place728850Fn>(0x00722c40u)(entry, matrix);
    }
    const unsigned low = At<unsigned short>(self, 0x4u);
    const unsigned upper = At<unsigned>(entry, 0x18u) & 0xffff0000u;
    const unsigned combined = upper | low;
    At<unsigned>(entry, 0x18u) = combined;
    // The i686 64-bit reply exposes the original EDX:EAX physical outputs.
    return (static_cast<unsigned long long>(combined) << 32) | upper;
}
namespace {

// 0x00731870 WhatSectionsShouldWeDraw: thiscall (the cull info passed on
// in ecx untouched), `ret 0xc`; answers how many section numbers it wrote.
using What731b10Fn = int NFS_THISCALL(void* self, short* sections, int most,
                                      void* view);
// 0x00729640 ScenerySectionHeader::TreeCull: thiscall, `ret 0x4`.
using Cull731b10Fn = void NFS_THISCALL(void* header, void* view);

}  // namespace

// 0x00731B10, 105 bytes. GrandSceneryCullInfo::CullView (name from the
// reference map). Up to 0x80 section numbers into a 0x100-byte frame
// buffer; for each non-negative one whose slot in 0x009A3BB0 is loaded,
// has a header at +0x04 and that header a tree at +0x28, the tree is culled
// against the view. thiscall, `ret 0x4`.
void NFS_THISCALL CullView_731b10(void* self, void* view) {
    short sections[0x80];
    const int count =
        ::nfs::CodeAt<What731b10Fn>(0x00731870u)(self, sections, 0x80, view);
    void** const table = ::nfs::OpaqueAt<void*>(::nfs::world::VisibleSectionManager::Shared().SectionSlotAddress());
    void* headers[0x80];
    unsigned headerCount = 0;
    for (int i = 0; i < count; ++i) {
        const int number = sections[i];
        if (number < 0) {
            continue;
        }
        void* const loaded = table[number];
        if (loaded == nullptr) {
            continue;
        }
        void* const header = At<void*>(loaded, 0x4u);
        if (header != nullptr && At<int>(header, 0x28u) != 0) {
            headers[headerCount++] = header;
        }
    }
    if (::nfs::world::TryParallelTreeCull(headers, headerCount, view)) return;
    for (unsigned i = 0; i < headerCount; ++i)
        ::nfs::Named<Cull731b10Fn>(&::nfs::world::ScenerySectionHeader_TreeCull)(headers[i], view);
    ::nfs::platform::RecordCullBatch(headerCount, 0, 0, 0, false);
}
// 0x004FD5E0 DefragFixer::Fix on the object at 0x009160B0: thiscall,
// ret 0x4, answers the relocated pointer.
using Fix7425f0Fn = unsigned NFS_THISCALL(
    ::nfs::render::DefragFixer* fixer, unsigned address);

void* Fix_7425f0(void* pointer) {
    auto& map = ::nfs::render::CurrentDefragRelocationMap();
    const auto fix = ::nfs::Named<Fix7425f0Fn>(&::nfs::render::DefragFixer_Fix);
    return reinterpret_cast<void*>(fix(&map.bounds, reinterpret_cast<unsigned>(pointer)));
}

// 0x007425F0, 133 bytes. CarRenderInfo::Refresh: relocate the three
// pointers at +0x1284..+0x128C, then the +0x10 payload of every node of
// the 0x1C list heads at +0x15C (8 bytes apart). thiscall, ret.
void NFS_THISCALL Refresh_7425f0(void* self) {
    At<void*>(self, 0x1284u) = Fix_7425f0(At<void*>(self, 0x1284u));
    At<void*>(self, 0x1288u) = Fix_7425f0(At<void*>(self, 0x1288u));
    At<void*>(self, 0x128cu) = Fix_7425f0(At<void*>(self, 0x128cu));
    unsigned char* head = static_cast<unsigned char*>(self) + 0x15cu;
    for (int count = 0x1c; count != 0; --count, head += 8) {
        for (void* node = *reinterpret_cast<void**>(head); node != head;
             node = *static_cast<void**>(node)) {
            void* const payload = At<void*>(node, 0x10u);
            if (payload != nullptr) {
                At<void*>(node, 0x10u) = Fix_7425f0(payload);
            }
        }
    }
}

// Object +0x44 slot: thiscall, no stack words.
using Slot75aad0Fn = void NFS_THISCALL(void* self);
// 0x00747950 ServiceSpaceNodes, 0x00462520 bRefreshTweaker: cdecl.
// 0x00755450 / 0x00755590 DebugWorld hot positions: thiscall, no stack
// words (neither reads ecx).
using This75aad0Fn = void NFS_THISCALL(void* self);
// 0x00755340 DebugVehicleSelection::SwitchPlayerVehicle: thiscall, ret 0x4.
using Switch75aad0Fn = void NFS_THISCALL(void* self, void* vehicle);

// 0x0075AAD0, 163 bytes. World_Service: poke the object at 0x009885C8,
// clear 0x00903290, service space nodes and the track streamer
// (0x009AA9D0), notify GManager (0x0091E00C), switch to the next debug
// vehicle when 0x009B08FD asks, then the debug world's save / jump hot
// positions (0x009B0900). cdecl, ret.
void WorldService_75aad0() {
    void* const object = Global<void*>(::nfs::sim::CinematicDirectorAddress());
    Global<unsigned>(NFS_AT(data_00903290)) = 0;
    if (object != nullptr) {
        Slot<Slot75aad0Fn>(object, 0x44u)(object);
    }
    Global<unsigned>(NFS_AT(data_00903290)) = 0;
    ::nfs::world::SpaceNode::ServiceDeferredDeletes();
    ::nfs::world::ServiceTrackStreamingGameState(
        &::nfs::world::TrackStreamer::Current());
    auto* const manager = ::nfs::attrib::GameplayManager::Current();
    if (manager != nullptr) {
        ::nfs::attrib::GameplayManager::NotifyWorldService(manager);
    }
    if (Global<unsigned char>(NFS_AT(bss_009B08FD)) != 0) {
        void* const selection = NFS_OBJ(debugVehicleSelection);
        void* const* const begin = At<void* const*>(selection, 0x20u);
        const unsigned count =
            begin == nullptr
                ? 0u
                : static_cast<unsigned>(
                      At<void* const*>(selection, 0x24u) - begin);
        const unsigned index = (At<unsigned>(selection, 0x18u) + 1u) % count;
        At<unsigned>(selection, 0x18u) = index;
        ::nfs::CodeAt<Switch75aad0Fn>(0x00755340u)(
            selection, At<void* const*>(selection, 0x20u)[index]);
        Global<unsigned char>(NFS_AT(bss_009B08FD)) = 0;
    }
    void* const world = NFS_OBJ(bss_009B0900);
    ::nfs::CodeAt<This75aad0Fn>(0x00755450u)(world);
    ::nfs::CodeAt<This75aad0Fn>(0x00755590u)(world);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00731b10, nfs::world::CullView_731b10);
NFS_DIAGNOSTIC_CODE(0x00731b10, nfs::world::CullView_731b10);
NFS_BIND_CODE(0x00728850, nfs::world::AssignOverrides_728850);
NFS_DIAGNOSTIC_CODE(0x00728850, nfs::world::AssignOverrides_728850);
NFS_BIND_CODE(0x007425f0, nfs::world::Refresh_7425f0);
NFS_DIAGNOSTIC_CODE(0x007425f0, nfs::world::Refresh_7425f0);
NFS_BIND_CODE(0x0075aad0, nfs::world::WorldService_75aad0);
NFS_DIAGNOSTIC_CODE(0x0075aad0, nfs::world::WorldService_75aad0);
