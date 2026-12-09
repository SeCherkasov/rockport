#include "game/time/published_clock_ticks.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/sim/interface_index_storage.h"
#include "game/audio/legacy/class_008b1f28.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep06 {
long double Distance_4100a0(const float* a, const float* b);
using Distance_4100a0Fn = long double(const float* a, const float* b);
}  // namespace nfs::sweep06

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::audio {
void NFS_THISCALL Answer_71aff0(void* self);
void* NFS_THISCALL GetRoadblock_704e00(void* self);
}  // namespace nfs::audio
namespace nfs::frontend {
void NFS_THISCALL Hermes_Message_Deliver(void* self);
}  // namespace nfs::frontend
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl
namespace nfs::audio {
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
using PlainFn = void NFS_THISCALL(void* self);

// The words between two pointers, counted as the original does: the byte
// distance shifted right by two as a signed number.
unsigned Words(void* const* first, void* const* last) {
    return static_cast<unsigned>(
        static_cast<int>(reinterpret_cast<const unsigned char*>(last) -
                         reinterpret_cast<const unsigned char*>(first)) >> 2);
}

using ObjectFn = void* NFS_THISCALL(void* self);
using PlaceFn = const unsigned* NFS_THISCALL(void* self);
using FindFn = void* NFS_THISCALL(void* self, unsigned key);
using ReachFn = long double NFS_THISCALL(void* self);
using FlagFn = unsigned char NFS_THISCALL(void* self);
using HashFn = unsigned(const char* text);
using OpenFn = void* NFS_THISCALL(void* self, int flag);
} // namespace

// The elapsed product and comparison remain together, without an FP handoff.
void Class_008B1F28::UpdateObservedRoadblock(void* ai, void* roadblock) {
    const unsigned flags = field_24;
    if ((flags & 0x20000u) != 0u && At<void*>(this, 0x2c) != roadblock) {
        const int elapsed = NFS_OBJ(publishedWorldClockTicks) - field_1c;
        void* const tuning = At<void*>(ai, 0x184);
        if (static_cast<long double>(elapsed) * NFS_OBJ(sharedQuarterMillisecond) >=
            At<float>(tuning, 0x80)) {
            const unsigned taken = flags & 0xfffdffffu;
            At<void*>(this, 0x2c) = roadblock;
            field_24 = taken;
            if ((taken & 1u) != 0u) {
                field_24 = taken | 0x10000000u;
            }
            field_24 &= 0xfffffe00u;
            field_30 += 1;
        }
    }
}

void Class_008B1F28::ObserveListener(void* ai, void* roadblock, void* listener) {
    Slot<PlainFn>(roadblock, 0x1c)(roadblock);
    const unsigned* const heard =
        Slot<PlaceFn>(listener, 0xc)(listener);
    const unsigned place[3] = {heard[0], heard[1], heard[2]};
    void* const current = ::nfs::Named<ObjectFn>(&::nfs::audio::GetRoadblock_704e00)(ai);
    const unsigned* const spot = Slot<PlaceFn>(current, 0x38)(current);
    field_20 = static_cast<float>(
        ::nfs::Named<::nfs::sweep06::Distance_4100a0Fn>(&::nfs::sweep06::Distance_4100a0)(
            reinterpret_cast<const float*>(spot),
            reinterpret_cast<const float*>(place)));
    const unsigned seen = field_24;
    if ((seen & 1u) == 0u) {
        field_24 = seen | 0x10000001u;
        field_10 = NFS_OBJ(publishedWorldClockTicks);
    }
    AnnounceFirstEligibleMember(roadblock);
}

void Class_008B1F28::AnnounceFirstEligibleMember(void* roadblock) {
    void* const members = Slot<ObjectFn>(roadblock, 0x50)(roadblock);
    void** const first = At<void**>(members, 0x4);
    bool sent = false;
    if (first != nullptr && Words(first, At<void**>(members, 0x8)) != 0u) {
        for (void** at = first; at != At<void**>(members, 0x8); ++at) {
            void* const member = *at;
            void* const gauge = ::nfs::Named<FindFn>(&::nfs::stl::SortedFindValue8)(
                At<void*>(member, 0x4), CodeAddress(0x004038e0u));
            if (gauge == nullptr) {
                continue;
            }
            void* const probe = ::nfs::Named<FindFn>(&::nfs::stl::SortedFindValue8)(
                At<void*>(member, 0x4), CodeAddress(0x00404ff0u));
            if (!(Slot<ReachFn>(gauge, 0x74)(gauge) <=
                  NFS_OBJ(sharedFloatZero)) &&
                (probe == nullptr ||
                 Slot<FlagFn>(probe, 0x4)(probe) == 0)) {
                continue;
            }
            const unsigned now = field_24;
            if ((now & 2u) == 0u) {
                field_24 = now | 0x10000002u;
                const unsigned hash = ::nfs::Named<HashFn>(&::nfs::HashString)(
                    reinterpret_cast<const char*>(NFS_AT(rdata_008B26B4)));
                unsigned message[5];
                void* const sound =
                    ::nfs::CodeAt<OpenFn>(0x00469da0u)(message, 1);
                At<unsigned>(sound, 0x4) = hash;
                ::nfs::Named<PlainFn>(&::nfs::frontend::Hermes_Message_Deliver)(sound);
                sent = true;
            }
            break;
        }
    }
    if (!sent) {
        field_24 &= 0xfffffffdu;
    }
}

void Class_008B1F28::CheckObservationMode(void* ai) {
    const unsigned now = field_24;
    const unsigned mode = At<unsigned>(ai, 0x54);
    if (((now & 0x400u) != 0u) != ((mode & 1u) != 0u) ||
        ((now & 0x800u) != 0u) != ((mode & 2u) != 0u) ||
        ((now & 0x1000u) != 0u) != ((mode & 4u) != 0u)) {
        ::nfs::Named<PlainFn>(&::nfs::audio::Answer_71aff0)(this);
    }
}

// 0x0071ED00. The AI, listener and first subject are held across callbacks.
void NFS_THISCALL Class_008B1F28::Watch(Class_008B1F28* flow) {
    void* const ai = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (ai == nullptr) return;
    void* const listener = Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) != 0u
                               ? *Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset))
                               : nullptr;
    void* const roadblock = ::nfs::Named<ObjectFn>(&::nfs::audio::GetRoadblock_704e00)(ai);
    flow->UpdateObservedRoadblock(ai, roadblock);
    if (roadblock != nullptr && listener != nullptr &&
        (flow->field_24 & 0x20000u) == 0u) {
        flow->ObserveListener(ai, roadblock, listener);
    }
    flow->CheckObservationMode(ai);
}
} // namespace nfs::audio
NFS_BIND_CODE(0x0071ed00, nfs::audio::Class_008B1F28::Watch);
NFS_DIAGNOSTIC_CODE(0x0071ed00, nfs::audio::Class_008B1F28::Watch);
