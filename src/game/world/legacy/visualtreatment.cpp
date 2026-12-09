#include "game/sim/cinematic_storage.h"
#include "game/camera/controllers/camera_frame_state.h"
#include "game/sim/interface_index_storage.h"
#include "game/attrib/render/ivisualtreatment.h"
// IVisualTreatment::Update, 0x0074C000 of zWorld.obj. Its only caller is
// 0x006DE300.
//
// The name is the reference map's; ours said nothing about the body
// (sub_0074C000). Two of the class's other methods are already restored --
// UpdateHeat in attrib/ivisualtreatment.cpp and UpdateVisualLook in
// world/ivisualtreatmentupdate.cpp; this one goes where the translation
// unit says, which is the world.
//
// Convention: `this` in ecx (`mov ebx,ecx` at 0x0074C005) and `ret 0x4` at
// two exits -- thiscall over one stack word, the subject whose treatment is
// being brought up to date. Nothing is answered.
//
// It does three separate things, and the middle one is what the body is for.
//
// First it looks the subject up in the global list at 0x0092D87C, whose
// count is at 0x0092D884, by asking each entry's slot 0x2C for something it
// can match against +0x4 of the subject. The entry that matches hands out
// its owner through slot 0x04, and two components are taken out of that
// owner: the one keyed by 0x004037E0, which is the heat source, and the one
// keyed by 0x00404020, which is the pursuit state. Either can stay null --
// a list that never matches, or an owner that is null, leaves both so.
//
// Then it steers the first of the two blocks the treatment keeps, at +0x1D0.
// A non-null 0x009885C8 clears three of its words outright. Otherwise the
// block is driven to one or to nought: to one when the rear-view treatment
// at 0x0092C678 says yes to its slot 0x04 or the byte at 0x00911054 is set,
// and to nought when neither. Both writes are made only when the block is
// not already there, and both stamp +0x4 with the frame word at 0x008F8308,
// which is how the block says when it last changed.
//
// Then the heat itself. A treatment whose first word is nought asks the heat
// source for its level (slot 0x04) and whether it is engaged (slot 0x28),
// hands both to UpdateHeat and keeps the level at +0x1E4; a treatment whose
// first word is set goes to UpdateVisualLook instead and does neither.
//
// Last, the second block at +0x1D4 is driven the same way by the pursuit
// component's slot 0x20 -- to one, which also puts one into +0x8 and nought
// into +0x4, or to nought. The compare that follows the one-path can only
// say "already there", because the word it reads is the one just written;
// that is the original's own shape and it is kept.
//
// The float comparisons are `fucompp` under `test ah,0x44`, which leaves
// only "equal" on the skipping side: an unordered pair writes along with an
// unequal one, exactly as C++ `!=` does. The compare at 0x0074C104 is not a
// float compare at all -- it is the word against the bits of 1.0f -- and it
// is written as a word here, with the writes to the same field going through
// StoreWord so that reading it as a float elsewhere stays legal.

#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void NFS_THISCALL IVisualTreatment_UpdateHeat(void* self, void* , float when, unsigned char engaged);
}  // namespace nfs::attrib
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl
namespace nfs::world {
void NFS_THISCALL IVisualTreatment_UpdateVisualLook(void* self);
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

void* const* VtableOf(void* object) {
    return *reinterpret_cast<void* const* const*>(object);
}

// Slots 0x04 and 0x2C of a list entry answer a pointer; slot 0x04 of the
// rear-view treatment and slots 0x20 and 0x28 of the components answer a
// byte; slot 0x04 of the heat source answers a float. All are thiscall with
// no stack argument.
using GetFn = void* NFS_THISCALL(void* self);
using AskFn = unsigned char NFS_THISCALL(void* self);
using LevelFn = float NFS_THISCALL(void* self);

inline void* Get(void* object, unsigned slot) {
    return reinterpret_cast<GetFn*>(VtableOf(object)[slot / 4])(object);
}

inline unsigned char Ask(void* object, unsigned slot) {
    return reinterpret_cast<AskFn*>(VtableOf(object)[slot / 4])(object);
}

// 0x005D59F0, ours (stl/sortedmap.cpp, SortedFindValue8). Thiscall, one
// stack argument, `ret 0x4`; the key is the address of the routine that
// services the entry.
using FindValueFn = void* NFS_THISCALL(void* map, unsigned key);
// 0x0074BC20, ours (attrib/bound74bc20.cpp). Thiscall, three stack
// arguments, `ret 0xC`; the first of the three it never reads.
using HeatFn = void NFS_THISCALL(void* self, void* subject, float level,
                                 unsigned char engaged);
// 0x0073E2F0, ours (world/ivisualtreatmentupdate.cpp). Thiscall, no stack
// argument.
using LookFn = void NFS_THISCALL(void* self);

constexpr auto kRearView = NFS_DATA_LOCATION(bss_0092C678);
constexpr auto kList = [] { return ::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset); };
constexpr auto kListCount = [] { return ::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset); };
constexpr auto kOverride = [] { return ::nfs::sim::CinematicDirectorAddress(); };
constexpr auto kForced = [] { return reinterpret_cast<unsigned>(&::nfs::camera::CurrentDriveCameraState().primaryBlendActive); };
constexpr auto kFrameWord = NFS_DATA_LOCATION(data_008F8308);
constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);   // 0.0
constexpr auto kOne = NFS_DATA_LOCATION(sharedUnitAndBaseInterface);    // 1.0
constexpr unsigned kOneBits = 0x3f800000u;

inline void* FindComponent(void* owner, unsigned key) {
    return ::nfs::Named<FindValueFn>(&::nfs::stl::SortedFindValue8)(At<void*>(owner, 0x4u),
                                                   key);
}

// The stamp both blocks carry when they change.
inline void Stamp(void* block) {
    At<void*>(block, 0x4u) = Global<void*>(NFS_LOCATION_ADDRESS(kFrameWord));
}

}  // namespace

void NFS_THISCALL IVisualTreatment_Update(void* self, void* subject) {
    auto* const visual_treatment = static_cast<::nfs::attrib::IVisualTreatment*>(self);
    // 0x0074C007..0x0074C022.
    void* const mirror = Global<void*>(NFS_LOCATION_ADDRESS(kRearView));
    const bool mirrored = mirror != nullptr && Ask(mirror, 0x4u) != 0;

    // 0x0074C027..0x0074C09F. The base and the count are both re-read at the
    // bottom of every turn, as the original re-reads them.
    void* heat = nullptr;
    void* pursuit = nullptr;
    for (void** walk = Global<void**>(NFS_LOCATION_ADDRESS(kList));
         walk != Global<void**>(NFS_LOCATION_ADDRESS(kList)) + Global<unsigned>(NFS_LOCATION_ADDRESS(kListCount));
         ++walk) {
        void* const entry = *walk;
        if (Get(entry, 0x2cu) != At<void*>(subject, 0x4u)) {
            continue;
        }
        void* const owner = Get(entry, 0x4u);
        if (owner != nullptr) {
            heat = FindComponent(owner, CodeAddress(0x004037e0u));
            pursuit = FindComponent(owner, CodeAddress(0x00404020u));
        }
        break;
    }

    // 0x0074C0A5..0x0074C112.
    if (Global<void*>(NFS_LOCATION_ADDRESS(kOverride)) != nullptr) {
        void* const block = visual_treatment->field_1d0;
        if (block != nullptr) {
            At<int>(block, 0x8u) = 0;
            ::nfs::StoreWord<unsigned>(block, 0xcu, 0u);
            At<int>(block, 0x4u) = 0;
        }
    } else if (mirrored || Global<unsigned char>(NFS_LOCATION_ADDRESS(kForced)) != 0) {
        void* const block = visual_treatment->field_1d0;
        if (At<unsigned>(block, 0xcu) != kOneBits) {
            ::nfs::StoreWord<unsigned>(block, 0xcu, kOneBits);
            Stamp(block);
        }
    } else {
        void* const block = visual_treatment->field_1d0;
        if (At<float>(block, 0xcu) != Global<float>(NFS_LOCATION_ADDRESS(kZero))) {
            ::nfs::StoreWord<unsigned>(block, 0xcu, 0u);
            Stamp(block);
        }
    }

    // 0x0074C115..0x0074C164.
    if (visual_treatment->field_0 == 0) {
        volatile float slot = 0.0f;
        unsigned char engaged = 0;
        if (heat != nullptr) {
            slot = reinterpret_cast<LevelFn*>(VtableOf(heat)[0x4 / 4])(heat);
            engaged = Ask(heat, 0x28u);
        }
        const float level = slot;
        ::nfs::Named<HeatFn>(&::nfs::attrib::IVisualTreatment_UpdateHeat)(self, subject, level, engaged);
        visual_treatment->field_1e4 = level;
    } else {
        ::nfs::Named<LookFn>(&::nfs::world::IVisualTreatment_UpdateVisualLook)(self);
    }

    // 0x0074C169..0x0074C1B9.
    if (pursuit == nullptr) {
        return;
    }
    float wanted;
    if (Ask(pursuit, 0x20u) != 0) {
        void* const block = visual_treatment->field_1d4;
        ::nfs::StoreWord<unsigned>(block, 0x8u, kOneBits);
        ::nfs::StoreWord<unsigned>(block, 0xcu, kOneBits);
        At<int>(block, 0x4u) = 0;
        wanted = Global<float>(NFS_LOCATION_ADDRESS(kOne));
    } else {
        wanted = Global<float>(NFS_LOCATION_ADDRESS(kZero));
    }

    void* const block = visual_treatment->field_1d4;
    if (At<float>(block, 0xcu) != wanted) {
        At<float>(block, 0xcu) = wanted;
        Stamp(block);
    }
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0074c000, nfs::world::IVisualTreatment_Update);
NFS_DIAGNOSTIC_CODE(0x0074c000, nfs::world::IVisualTreatment_Update);
