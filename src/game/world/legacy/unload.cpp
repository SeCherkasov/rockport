#include "core/original_data/shared/shared_text_separators.h"
#include "core/original_data/shared/race_effect_mode_override.h"
#include "game/car/original_data/car_resource_slots.h"
#include "game/race/session/session_race_settings.h"
#include "game/sim/interface_index_storage.h"
#include "game/race/status/race_publication.h"
#include "game/memory/runtime_memory.h"
#include "game/memory/scalar_deleting_storage.h"
#include "game/sim/registered_interface.h"
#include "game/world/effects/skid_set.h"
#include "game/world/effects/skid_clan.h"
#include "game/car/render/car_render_info_lifetime.h"
#include "game/world/effects/car_effect_resources.h"
#include "game/world/scenery/visible_zone_marker.h"
#include "game/world/roads/wroadnav.h"
#include <cstdlib>
#include "game/world/legacy/wheelloadrecord.h"
#include "game/world/legacy/skinlayer.h"
#include "game/world/vehicles/car_texture_usage.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/world/parameters/parameteraccessor.h"
#include "core/original_data/shared/objects.h"
#include "game/camera/controllers/ice_manager_storage.h"
#include "game/world/original_data/objects.h"
#include "game/sim/original_data/objects.h"

#include "game/memory/legacy/memory.h"
#include "game/memory/pools/objpool.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.

namespace nfs::file {
void ResetCameraShakers();
}  // namespace nfs::file
namespace nfs::math {
void ResetWorldTime();
}  // namespace nfs::math
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl
namespace nfs::str {
unsigned Hash(const char* text);
}  // namespace nfs::str
namespace nfs::sweep19 {
void ResetBothViews_749d70();
}  // namespace nfs::sweep19
namespace nfs::sweep38 {
void NFS_THISCALL CollectTrackKeys_478320(void* self);
}  // namespace nfs::sweep38
namespace nfs::world {
void NFS_THISCALL CarLoader_ServiceLoading(void* self);
void Reset_480ce0();
void* GetAutoParameterAccessors_7585b0();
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

using Void733a20Fn = void();
using Method733a20Fn = void NFS_THISCALL(void* self);

}  // namespace

// 0x00733A20, 104 bytes. Track start-up: ResetWorldTime, 0x00478320 on
// 0x008EE320, InitCarEffects, InitClans,
// InitSkids with 0x200 slots when byte 0x00904FF9 or 0x009B0894 is set and
// 0x80 otherwise, ResetCameraShakers, 0x00480CE0, InitVisibleZones,
// ResetZoneVisitInfos on 0x009AA540, and a tail jump to 0x00749D70.
// cdecl, no arguments.
void InitTrack_733a20() {
    // Keep the original raw frame, publication/read order and physical relays.
    __asm__ volatile(
        ".intel_syntax noprefix\n\t"
        "call " NFS_ASM_CODE(6635568) "\n\t"
        "mov ecx,OFFSET FLAT:" NFS_ASM_AT(iceManagerStorage, +0x0, 0x008ee320) "\n\t"
        "call " NFS_ASM_CODE(4686624) "\n\t"
        "call %P[initializeCarEffects]\n\t"
        "call %P[initializeClanPool]\n\t"
        "mov cl,BYTE PTR [" NFS_ASM_AT(nfs_session_race_settings, +0x41, 0x00904ff9) "]\n\t"
        "test cl,cl\n\t"
        "mov eax,0x80\n\t"
        "jne .L733a20_733a5c_%=\n\t"
        "mov ecx,DWORD PTR [" NFS_ASM_AT(raceEffectModeOverride, +0x0, 0x009b0894) "]\n\t"
        "test ecx,ecx\n\t"
        "je .L733a20_733a61_%=\n\t"
        ".L733a20_733a5c_%=:\n\t"
        "mov eax,0x200\n\t"
        ".L733a20_733a61_%=:\n\t"
        "push eax\n\t"
        "call %P[initializeSkidResources]\n\t"
        "add esp,0x4\n\t"
        "call " NFS_ASM_CODE(6603632) "\n\t"
        "call " NFS_ASM_CODE(4721888) "\n\t"
        "call %P[initializeMarker]\n\t"
        "mov ecx,OFFSET FLAT:" NFS_ASM_AT(nfs_track_path_manager, +0x0, 0x009aa540) "\n\t"
        "call " NFS_ASM_CODE(7482896) "\n\t"
        "jmp " NFS_ASM_CODE(7642480) "\n\t"
        ".att_syntax prefix"
        :
        : [initializeMarker] "i"(&::nfs::world::VisibleZoneMarker::Initialize),
          [initializeCarEffects] "i"(&::nfs::world::CarEffectResources::Initialize),
          [initializeClanPool] "i"(&::nfs::world::SkidClan::InitializePool),
          [initializeSkidResources] "i"(&::nfs::world::SkidSet::InitializeResources)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x00460BF0 bStringHash, 0x00460C70 bStrCpy, 0x00460ED0 bStrCat: cdecl.
using Hash7493a0Fn = unsigned(const char* text);
using Copy7493a0Fn = void(char* target, const char* source);
using Cat7493a0Fn = char* (char* target, const char* first,
                         const char* second);
// 0x00739730 CarPart::GetAttribute: thiscall, ret 0x8.
using Attribute7493a0Fn = void* NFS_THISCALL(void* part, unsigned key,
                                             int index);

// 0x007493A0, 191 bytes. GetVinylLayerHash: the part's TEXTURE attribute
// names an entry of the string pool at 0x009B09BC; the answer hashes
// "<layer name>" + ("_PRECOM_" when 0x009B09FC is set or kind is 2, else
// "_") + that entry. Layer names are 0xD0-byte records at 0x009B09D8,
// the name at +0x10. cdecl, ret.
unsigned GetVinylLayerHash_7493a0(void* part, int layer, int kind) {
    const unsigned key =
        ::nfs::Named<Hash7493a0Fn>(&::nfs::str::Hash)(
            reinterpret_cast<const char*>(NFS_AT(rdata_008B4C44)));
    void* const attribute =
        ::nfs::CodeAt<Attribute7493a0Fn>(0x00739730u)(part, key, 0);
    if (attribute == nullptr) {
        return 0;
    }
    const unsigned entry = NFS_OBJ(bss_009B09BC) +
                           At<unsigned>(attribute, 0x4u) * 4u;
    if (::nfs::Opaque(entry) == 0) {
        return 0;
    }
    char text[0x40];
    ::nfs::CodeAt<Copy7493a0Fn>(0x00460c70u)(
        text, reinterpret_cast<const char*>(NFS_OBJ(bss_009B09D8) +
                                            layer * 0xd0u + 0x10u));
    const char* const suffix =
        Global<int>(NFS_AT(alternateVinylResourceMode)) != 0 || kind == 2
            ? reinterpret_cast<const char*>(NFS_AT(rdata_008B4C38))
            : reinterpret_cast<const char*>(NFS_AT(underscoreSeparator));
    ::nfs::CodeAt<Cat7493a0Fn>(0x00460ed0u)(text, text, suffix);
    ::nfs::CodeAt<Cat7493a0Fn>(0x00460ed0u)(
        text, text, reinterpret_cast<const char*>(entry));
    return ::nfs::Named<Hash7493a0Fn>(&::nfs::str::Hash)(text);
}

// 0x007528D0, 106 bytes. LoadedSkin::GetTextureHashes: zero `count`
// words of `hashes`, gather the skin's texture info from +0x08 / +0x14,
// then copy either the first table (count at +0x2B8) or the second
// (at +0x15C, count at +0x2BC) into `hashes`, returning the selected
// count in eax, or -1 when the whole table cannot be copied safely.
// Thiscall, ret 0xc.
int NFS_THISCALL GetTextureHashes_7528d0(void* self, unsigned* hashes,
                                          unsigned count, int first) {
    ::nfs::FillWords(hashes, 0u, count);
    unsigned info[0xe0];
    CarTextureUsage::BuildForRide(reinterpret_cast<CarTextureUsageRecord*>(info),
        At<void*>(self, 0x8u), static_cast<int>(At<unsigned>(self, 0x14u)));
    const unsigned selected_count =
        info[(first != 0 ? 0x2b8u : 0x2bcu) / 4u];
    // Both source tables have 0x57 DWORDs. Reject a malformed or oversized
    // run whole, so the caller can retry without losing part of its key set.
    constexpr unsigned table_capacity = 0x15cu / sizeof(unsigned);
    if (selected_count > table_capacity || selected_count > count) return -1;
    ::nfs::CopyWords(hashes, first != 0 ? info : info + 0x15cu / 4u,
                     selected_count);
    return static_cast<int>(selected_count);
}

// 0x005D59F0 UTL::COM::Object::_IList::Find: thiscall, ret 0x4.
using Find754c30Fn = void* NFS_THISCALL(void* list, unsigned id);
// Interface +0x08 and object +0x04 slots: thiscall, no stack words.
using Get754c30Fn = void* NFS_THISCALL(void* self);
// 0x005E8B20 GRaceStatus::GetRacerInfo: thiscall, ret 0x4.
using RacerInfo754c30Fn = void* NFS_THISCALL(void* status, void* racer);

// 0x00754C30, 182 bytes. Finds, among the objects listed at 0x0092D84C
// (count at 0x0092D854), the one whose interface 0x00402840 answers
// `self`, stores its +0x04 slot's answer in *found and, when nonzero,
// tail-calls GRaceStatus::GetRacerInfo on it (status at 0x0091E000).
// Answers null otherwise. thiscall, ret 0x4.
void* NFS_THISCALL FindRacerInfo_754c30(void* self, void** found) {
    if (Global<void*>(::nfs::race::PublishedRaceStatus::Address()) == nullptr ||
        Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(offsetof(::nfs::sim::InterfaceIndex, count))) == 0) {
        return nullptr;
    }
    void* object = *Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(offsetof(::nfs::sim::InterfaceIndex, words)));
    while (object != nullptr) {
        void* const face = ::nfs::Named<Find754c30Fn>(&::nfs::stl::SortedFindValue8)(
            At<void*>(object, 0x4u),
                sim::RegisteredInterface::Key<sim::RegisteredInterface::Kind::OnlinePlayer>());
        if (face != nullptr && Slot<Get754c30Fn>(face, 0x8u)(face) == self) {
            void* const racer = Slot<Get754c30Fn>(object, 0x4u)(object);
            *found = racer;
            if (racer != nullptr) {
                return ::nfs::CodeAt<RacerInfo754c30Fn>(0x005e8b20u)(
                    Global<void*>(::nfs::race::PublishedRaceStatus::Address()), racer);
            }
        }
        void** it = Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(offsetof(::nfs::sim::InterfaceIndex, words)));
        void** const end = it + Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(offsetof(::nfs::sim::InterfaceIndex, count)));
        while (it != end && *it != object) {
            ++it;
        }
        if (it == end || ++it == end) {
            return nullptr;
        }
        object = *it;
    }
    return nullptr;
}

// 0x007585B0 GetAutoParameterAccessors: cdecl, answers the list head.
using Accessors75a650Fn = void*();
// 0x0045D3A0 bList::TraversebList: thiscall, ret 0x4.
using Traverse75a650Fn = int NFS_THISCALL(void* list, void* node);
// The base destructor the original reaches through the vtable slot at
// 0x008B4C68 (a pointer in .rdata, read, then called on this).
using Base75a650Fn = void NFS_THISCALL(void* self);

void Unlink_75a650(void* node) {
    void* const next = At<void*>(node, 0x0u);
    void* const prev = At<void*>(node, 0x4u);
    At<void*>(prev, 0x0u) = next;
    At<void*>(next, 0x4u) = prev;
}

// 0x0075A650, 107 bytes. An auto-parameter accessor's destructor: set
// the vtable 0x008B4C60, run the base slot, leave its current list when
// linked (+0x0C), park at the accessors list's tail when +0x10 is set,
// and leave again if the list holds it. thiscall, ret.
void NFS_THISCALL Destroy_75a650(void* self) {
    auto* const parameteraccessor = static_cast<::nfs::world::ParameterAccessor*>(self);
    At<unsigned>(self, 0x0u) = NFS_AT(rdata_008B4C60);
    Global<Base75a650Fn*>(NFS_AT(rdata_008B4C60, 0x8))(self);
    void* const node = static_cast<unsigned char*>(self) + 0x4u;
    if (At<int>(self, 0xcu) != 0) {
        void* const next = parameteraccessor->field_4;
        void* const prev = parameteraccessor->field_8;
        At<void*>(prev, 0x0u) = next;
        At<void*>(next, 0x4u) = prev;
    }
    At<int>(self, 0xcu) = 0;
    if (At<int>(self, 0x10u) != 0) {
        void* const head = ::nfs::Named<Accessors75a650Fn>(&::nfs::world::GetAutoParameterAccessors_7585b0)();
        void* const tail = At<void*>(head, 0x4u);
        At<void*>(tail, 0x0u) = node;
        At<void*>(head, 0x4u) = node;
        At<void*>(node, 0x4u) = tail;
        At<void*>(node, 0x0u) = head;
    }
    void* const head = ::nfs::Named<Accessors75a650Fn>(&::nfs::world::GetAutoParameterAccessors_7585b0)();
    if (::nfs::CodeAt<Traverse75a650Fn>(0x0045d3a0u)(head, node) != 0) {
        ::nfs::Named<Accessors75a650Fn>(&::nfs::world::GetAutoParameterAccessors_7585b0)();
        Unlink_75a650(node);
    }
}

// 0x007781E0, 108 bytes. WRoadNav::InitAtPath: find the closest point on
// the path to `point`; without one clear the segment (+0x8E) and the
// valid flag (+0x50), else start at that segment. The original keeps the
// found segment in the argument's own stack slot. thiscall, ret 0x8.
void NFS_THISCALL InitAtPath_7781e0(void* self, unsigned point, int flag) {
    union ParameterSlot { unsigned word; float number; } parameter{0};
    union SegmentSlot { unsigned word; unsigned short halves[2]; } segment{point};
    float forward[3];
    float where[3];
    if (!static_cast<WRoadNav*>(self)->FindClosestOnPath(
            reinterpret_cast<const float*>(point), where, forward,
            &segment.halves[0], &parameter.number)) {
        At<unsigned short>(self, 0x8eu) = 0;
        At<unsigned char>(self, 0x50u) = 0;
        return;
    }
    static_cast<WRoadNav*>(self)->SeatOnLink(static_cast<short>(segment.word), parameter.word,
                                           where, forward, static_cast<unsigned char>(flag));
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00733a20, nfs::world::InitTrack_733a20);
NFS_DIAGNOSTIC_CODE(0x00733a20, nfs::world::InitTrack_733a20);
NFS_BIND_CODE(0x007493a0, nfs::world::GetVinylLayerHash_7493a0);
NFS_DIAGNOSTIC_CODE(0x007493a0, nfs::world::GetVinylLayerHash_7493a0);
NFS_BIND_CODE(0x007528d0, nfs::world::GetTextureHashes_7528d0);
NFS_DIAGNOSTIC_CODE(0x007528d0, nfs::world::GetTextureHashes_7528d0);
NFS_BIND_CODE(0x00754c30, nfs::world::FindRacerInfo_754c30);
NFS_DIAGNOSTIC_CODE(0x00754c30, nfs::world::FindRacerInfo_754c30);
NFS_BIND_CODE(0x0075a650, nfs::world::Destroy_75a650);
NFS_DIAGNOSTIC_CODE(0x0075a650, nfs::world::Destroy_75a650);
NFS_BIND_CODE(0x007781e0, nfs::world::InitAtPath_7781e0);
NFS_DIAGNOSTIC_CODE(0x007781e0, nfs::world::InitAtPath_7781e0);

NFS_BIND_CODE(0x0075c230,
    nfs::memory::DeleteOwnedStorage<0x0075c230, &nfs::world::Destroy_75a650>);
NFS_DIAGNOSTIC_CODE(0x0075c230,
    nfs::memory::DeleteOwnedStorage<0x0075c230, &nfs::world::Destroy_75a650>);
