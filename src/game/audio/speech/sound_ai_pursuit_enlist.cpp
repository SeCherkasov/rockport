#include "core/original_data/shared/shared_float_operands.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/speech/speech_cache_owner.h"
#include "game/audio/legacy/soundai.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "game/memory/pools/slotpool.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int NFS_THISCALL Channel_705060(void*, int id);
int NFS_THISCALL TakePendingOfKind_70db50(void* self, int kind);
void NFS_THISCALL Rekey_4ce3d0(void* self, unsigned key, unsigned value);
void* NFS_THISCALL GetRoadblock_704e00(void* self);
}  // namespace nfs::audio
namespace nfs::math {
long double RandomScaled(float scale);
unsigned RandomBelow(unsigned bound);
}  // namespace nfs::math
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
using PlainFn = unsigned NFS_THISCALL (void* self);
using ObjectFn = void* NFS_THISCALL(void* self);
using WordFn = unsigned NFS_THISCALL(void* self);
using IntFn = int NFS_THISCALL(void* self);
using FindFn = void* NFS_THISCALL(void* self, unsigned key);
using ModelFn = int NFS_THISCALL(void* self);
using HolderFn = void* NFS_THISCALL(void* self, unsigned handle);
using PlaceFn = const unsigned* NFS_THISCALL(void* self);
using FlagFn = unsigned char NFS_THISCALL(void* self);
using ReachFn = long double NFS_THISCALL(void* self);
using NamedFn = int NFS_THISCALL(void* self, unsigned hash);
using DropFn = void NFS_THISCALL(void* self, unsigned key,
                                 unsigned handle);
using TakeFn = void NFS_THISCALL(void* self, unsigned value);
using QueueFn = int NFS_THISCALL(void* self, int choice);
using BuildFn = void* NFS_THISCALL(void* self, int key, unsigned handle,
                                   int kind, unsigned record);
using CountFn = void NFS_THISCALL(void* self, unsigned count);
using FileFn = void NFS_THISCALL(void* self, unsigned handle, void* cop);
using AppendFn = void NFS_THISCALL(void* self, int value);
using DrawFn = long double(float scale);


// The count 0x00712180 is asked to reserve: the eight-byte pursuer entries
// at +0x5C of the sound AI, none while +0x5C is null.
unsigned Pursuers(void* ai) {
    const unsigned first = At<unsigned>(ai, 0x5c);
    if (first == 0u) {
        return 0u;
    }
    return static_cast<unsigned>(
        static_cast<int>(At<unsigned>(ai, 0x60) - first) >> 3);
}

// The words between two pointers, counted as the original does: the byte
// distance shifted right by two as a signed number.
unsigned Words(void* const* first, void* const* last) {
    return static_cast<unsigned>(
        static_cast<int>(reinterpret_cast<const unsigned char*>(last) -
                         reinterpret_cast<const unsigned char*>(first)) >> 2);
}

// The kind a pursuer of model `model` takes when nothing names it: the
// table of 0x00705060, else one bit drawn by 0x0045DA30 among four.
// Model 0x6B takes none, and the caller gives up.
bool PickKind(void* self, int model, int* kind) {
    using TableFn = int NFS_THISCALL(void* self, int model);
    using BitsFn = unsigned(unsigned range);
    if (model == 0x6b) {
        return false;
    }
    const int listed = ::nfs::Named<TableFn>(&::nfs::audio::Channel_705060)(self, model);
    if (listed > 0) {
        *kind = listed;
    } else {
        *kind = 1 << ::nfs::Named<BitsFn>(&::nfs::math::RandomBelow)(4u);
    }
    return true;
}

}  // namespace

// A call-local enlistment, not an owned vehicle or voice. The values here
// are the original held replies; queue ends, busy flags and later state are
// still read at their original callback boundaries.
struct SoundAI::PursuitEnlistment {
    void* vehicle;
    unsigned handle;
    int model;
    bool atRoadblock;
    bool hunted;
    int kind;
    void* cop;
};

// 0x0071FA90: void thiscall1, RET4. Enlist one pursuit vehicle, retaining
// the original reuse/create policy and normal-path publication order.
void NFS_THISCALL SoundAI::EnlistPursuitVehicle(SoundAI* self, void* vehicle) {
    PursuitEnlistment enlistment;
    enlistment.vehicle = vehicle;
    if (!self->PreparePursuitEnlistment(enlistment)) {
        return;
    }
    self->SelectReusablePursuer(enlistment);
    if (!self->AcquirePursuitVoice(enlistment)) {
        return;
    }
    self->ActivatePursuitVoice(enlistment);
}

bool SoundAI::PreparePursuitEnlistment(PursuitEnlistment& enlistment) {
    void* const iface = ::nfs::Named<FindFn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(enlistment.vehicle, 0x4), CodeAddress(0x00403700u));
    void* const owner = Slot<ObjectFn>(enlistment.vehicle, 0x4)(enlistment.vehicle);
    enlistment.handle = Slot<WordFn>(owner, 0x34)(owner);
    Slot<PlainFn>(iface, 0x94)(iface);
    void* const body = Slot<ObjectFn>(iface, 0x48)(iface);
    enlistment.model = ::nfs::CodeAt<ModelFn>(0x00766130u)(body);
    enlistment.atRoadblock = false;
    enlistment.hunted = Slot<WordFn>(enlistment.vehicle, 0x50)(enlistment.vehicle) == 0xd37c806du;
    void* const roadblock = ::nfs::Named<ObjectFn>(&::nfs::audio::GetRoadblock_704e00)(this);
    if (roadblock != nullptr &&
        Slot<HolderFn>(roadblock, 0x58)(roadblock, enlistment.handle) == enlistment.vehicle) {
        enlistment.atRoadblock = true;
    }
    switch (Slot<WordFn>(enlistment.vehicle, 0x50)(enlistment.vehicle)) {
    case 0x38b38226u:
    case 0x54b10e38u:
    case 0x2e149eacu:
        enlistment.kind = 0x20;
        break;
    case 0x7a49cccbu:
    case 0xa4eb6688u:
    case 0xb2f32fe2u:
    case 0xd37c806du:
        enlistment.kind = 0x10;
        break;
    default:
        if (!PickKind(this, enlistment.model, &enlistment.kind)) {
            return false;
        }
        break;
    }
    return true;
}

void SoundAI::SelectReusablePursuer(PursuitEnlistment& enlistment) {
    enlistment.cop = nullptr;
    const bool queued =
        At<void**>(this, 0x6c) != nullptr &&
        Words(At<void**>(this, 0x6c), At<void**>(this, 0x70)) != 0u;
    if (!queued || !enlistment.hunted) {
        // Both points are copied word by word, as the original's `mov`s
        // copy them.
        float b[3];
        __builtin_memcpy(b, Slot<PlaceFn>(enlistment.vehicle, 0xc)(enlistment.vehicle), sizeof b);
        float a[3];
        __builtin_memcpy(a, &At<unsigned>(this, 0x10c), sizeof a);
        const long double dx = static_cast<long double>(a[0]) - b[0];
        const long double dy = static_cast<long double>(a[1]) - b[1];
        const long double dz = static_cast<long double>(a[2]) - b[2];
        volatile float squared = static_cast<float>(dz * dz + dy * dy +
                                                    dx * dx);
        volatile float apart = static_cast<float>(
            ::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(squared));
        const float distance = apart;
        for (unsigned char* entry = At<unsigned char*>(this, 0x5c);
             entry != At<unsigned char*>(this, 0x60); entry += 8) {
            void* const candidate = At<void*>(entry, 0x4);
            if (Slot<FlagFn>(candidate, 0x1a0)(candidate) != 0 ||
                enlistment.atRoadblock ||
                !(Slot<ReachFn>(candidate, 0x58)(candidate) > distance) ||
                Slot<FlagFn>(candidate, 0x1a0)(candidate) != 0) {
                continue;
            }
            enlistment.cop = candidate;
            break;
        }
    }
}

bool SoundAI::AcquirePursuitVoice(PursuitEnlistment& enlistment) {
    if (enlistment.cop != nullptr) {
        if (Slot<IntFn>(enlistment.cop, 0x34)(enlistment.cop) != enlistment.kind) {
            const int named = ::nfs::CodeAt<NamedFn>(0x00701190u)(
                this, Slot<WordFn>(enlistment.vehicle, 0x50)(enlistment.vehicle));
            if (named > 0) {
                enlistment.kind = named;
            } else if (!PickKind(this, enlistment.model, &enlistment.kind)) {
                return false;
            }
        }
        const unsigned key = Slot<WordFn>(enlistment.cop, 0x28)(enlistment.cop);
        ::nfs::Named<DropFn>(&::nfs::audio::Rekey_4ce3d0)(
            reinterpret_cast<unsigned char*>(this) + 0x58, key, enlistment.handle);
        Slot<TakeFn>(enlistment.cop, 0x2c)(enlistment.cop, enlistment.handle);
        const unsigned record =
            TakeSpeechRecord(this, enlistment.kind);
        Slot<TakeFn>(enlistment.cop, 0x3c)(enlistment.cop, static_cast<unsigned>(enlistment.kind));
        Slot<TakeFn>(enlistment.cop, 0x40)(enlistment.cop, record);
    } else {
        int choice;
        if (At<void**>(this, 0x6c) != nullptr &&
            Words(At<void**>(this, 0x6c), At<void**>(this, 0x70)) != 0u) {
            choice = enlistment.hunted ? 3 : (enlistment.atRoadblock ? 2 : 0);
        } else if (enlistment.hunted) {
            choice = 3;
        } else {
            return false;
        }
        const int word = ::nfs::Named<QueueFn>(&::nfs::audio::TakePendingOfKind_70db50)(this, choice);
        if (word <= 0) {
            return false;
        }
        const unsigned record =
            TakeSpeechRecord(this, enlistment.kind);
        void* block;
        void* const ai = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
        if (ai != nullptr &&
            At<int>(At<void*>(ai, 0x238), 0x18) !=
                At<int>(At<void*>(ai, 0x238), 0x2c)) {
            block = static_cast<::nfs::memory::SlotPool*>(At<void*>(ai, 0x238))
                        ->AllocateChain(1, nullptr);
        } else {
            block = NFS_OBJ(bss_00911FBC, .field_00);
        }
        // A failed build is walked as it is; the barrier keeps GCC from
        // folding the null branch away.
        enlistment.cop = ::nfs::Opaque(block != nullptr
                                ? ::nfs::CodeAt<BuildFn>(0x00707900u)(
                                      block, word, enlistment.handle, enlistment.kind, record)
                                : nullptr);
        Slot<CountFn>(enlistment.cop, 0x1c0)(enlistment.cop, Pursuers(this));
        ::nfs::CodeAt<FileFn>(0x004cf6b0u)(
            reinterpret_cast<unsigned char*>(this) + 0x58, enlistment.handle, enlistment.cop);
        ::nfs::CodeAt<AppendFn>(0x00712b70u)(
            &::nfs::audio::SharedSpeechCache(), word);
    }
    return true;
}

void SoundAI::ActivatePursuitVoice(PursuitEnlistment& enlistment) {
    Slot<PlainFn>(enlistment.cop, 0x54)(enlistment.cop);
    const int state = At<int>(this, 0x1d4);
    At<void*>(this, 0x100) = enlistment.cop;
    if ((state == 0 || state == 1) && !enlistment.atRoadblock &&
        At<int>(this, 0x138) == 2) {
        void* const held = At<void*>(this, 0x100);
        if (::nfs::Named<DrawFn>(&::nfs::math::RandomScaled)(1.0f) >
            NFS_OBJ(sharedFloatHalf)) {
            Slot<PlainFn>(held, 0xf4)(held);
        } else {
            Slot<PlainFn>(held, 0x9c)(held);
        }
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0071fa90, nfs::audio::SoundAI::EnlistPursuitVehicle);
NFS_DIAGNOSTIC_CODE(0x0071fa90, nfs::audio::SoundAI::EnlistPursuitVehicle);
