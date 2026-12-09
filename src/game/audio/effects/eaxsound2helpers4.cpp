#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/audio/legacy/class_00899200.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

namespace nfs::audio {
int PitchMultiplier_4ea620(unsigned cents);
using PitchMultiplier_4ea620Fn = int (unsigned cents);
}  // namespace nfs::audio

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void NFS_THISCALL ReleaseNodeCollections_4d98c0(void* self);
}  // namespace nfs::attrib
namespace nfs::audio {
int NFS_THISCALL Guarded_83179c(void* self, void* argument);
}  // namespace nfs::audio



// Attach, Destroy, Enter, Envelope and others, zEAXSound2.obj.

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

}  // namespace

namespace {


}  // namespace

// 0x004EA0D0, 337 bytes. Steps an envelope. The description is behind
// the first word of the context (**context): attack +0xC, decay +0x10
// and release +0x14 each hold a time in the low 12 bits (times 16.67,
// 0x0089906C; the attack kept wide, decay and release rounded, `fstp` at
// 0x004EA13A/0x004EA14E) and a curve in bits 12..15; +0x4 holds a signed
// 16-bit level. The state is the second word: at time +0x0,
// - attack strictly above the time (`test ah,0x41` + `jne` at
//   0x004EA16A): the curve 0x004E42A0 (cdecl) samples the attack curve at
//   _ftol(time * 32767 / attack);
// - else the time past the attack not strictly above the decay (same
//   mask, 0x004EA18C) gives 0;
// - else the time past attack + decay strictly below the release
//   (`test ah,0x5` + `jp` at 0x004EA19D) samples the release curve at
//   _ftol(32767 - past * 32767 / release); otherwise the time is reset to
//   0 and 0x7FFF is stored.
// A sampled value is stored at +0x1C as it is for a negative level and as
// 0x7FFF - value otherwise. Finally +0x18 = _ftol((32767 - +0x1C) *
// 3.05e-5 (0x00896AB8) * level). Stdcall, `ret 0x4`.
using Envelope4ea0d0CurveFn = int(int curve, int position, int flags);

void NFS_THISCALL Envelope_4ea0d0(void* /*self*/, void** context) {
    const unsigned char* const description =
        *static_cast<const unsigned char**>(context[0]);
    const unsigned attackWord = At<unsigned>(
        const_cast<unsigned char*>(description), 0xc);
    const int attackCurve = (static_cast<int>(attackWord) >> 12) & 0xf;
    const long double attack =
        static_cast<long double>(static_cast<int>(attackWord & 0xfffu)) *
        NFS_OBJ(rdata_0089906C, .field_00);
    volatile float decaySlot = static_cast<float>(
        static_cast<long double>(static_cast<int>(
            At<unsigned>(const_cast<unsigned char*>(description), 0x10) &
            0xfffu)) *
        NFS_OBJ(rdata_0089906C, .field_00));
    const unsigned releaseWord = At<unsigned>(
        const_cast<unsigned char*>(description), 0x14);
    const int releaseCurve = (static_cast<int>(releaseWord) >> 12) & 0xf;
    volatile float releaseSlot = static_cast<float>(
        static_cast<long double>(static_cast<int>(releaseWord & 0xfffu)) *
        NFS_OBJ(rdata_0089906C, .field_00));
    const int level = static_cast<short>(
        At<unsigned>(const_cast<unsigned char*>(description), 0x4) &
        0xffffu);
    const float decay = decaySlot;
    const float release = releaseSlot;
    unsigned char* const state = static_cast<unsigned char*>(context[1]);
    const float time = At<float>(state, 0x0);
    const long double full = NFS_OBJ(rdata_008969BC, .field_00);
    int sampled;
    bool store = true;
    if (attack > time) {
        sampled = ::nfs::CodeAt<Envelope4ea0d0CurveFn>(0x004e42a0u)(
            attackCurve,
            ::nfs::math::IntegerConversion::ToInt32(static_cast<long double>(time) * full /
                                     attack),
            0);
    } else if (!(static_cast<long double>(time) - attack > decay)) {
        At<int>(state, 0x1c) = 0;
        store = false;
    } else {
        const long double past =
            static_cast<long double>(time) - (attack + decay);
        if (past < release) {
            sampled = ::nfs::CodeAt<Envelope4ea0d0CurveFn>(0x004e42a0u)(
                releaseCurve,
                ::nfs::math::IntegerConversion::ToInt32(full - past * full / release), 0);
        } else {
            At<unsigned>(state, 0x0) = 0;
            At<int>(state, 0x1c) = 0x7fff;
            store = false;
        }
    }
    if (store) {
        At<int>(state, 0x1c) = level < 0 ? sampled : 0x7fff - sampled;
    }
    At<int>(state, 0x18) = ::nfs::math::IntegerConversion::ToInt32(
        (full - At<int>(state, 0x1c)) * NFS_OBJ(sharedSigned16NormalizationScale) * level);
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

using Grow4ea9b0Fn = void NFS_THISCALL(void* self, unsigned count);
using Allocate4ea9b0Fn = void* NFS_THISCALL(void* self, unsigned count,
                                            unsigned align);
using Next4ea9b0Fn = unsigned NFS_THISCALL(void* self, unsigned wanted);
using Reserve4ea9b0Fn = void NFS_THISCALL(void* self, unsigned count);
using Free4ea9b0Fn = void NFS_THISCALL(void* self, void* block,
                                       unsigned count);

// 0x004EA9B0, 188 bytes. Reserve for a vector of 0x14-byte records with an
// allocator in its table: growing past the capacity +0x8 notifies slot
// +0x14, takes a new block from slot +0x4 (count, 0x10) into +0x4 and the
// capacity; a different block receives the old records one by one (each
// insertion reserving again through this very address when full, as
// slot +0xC advises), and the old block goes back through slot +0x8 with
// the old capacity. Thiscall, `ret 0x4`.
void NFS_THISCALL Reserve_4ea9b0(void* self, unsigned count) {
    auto* const array = static_cast<::nfs::audio::Class_00899200*>(self);
    if (count <= array->field_8) {
        return;
    }
    Slot<Grow4ea9b0Fn>(self, 0x14u)(self, count);
    const unsigned capacity = array->field_8;
    unsigned char* const old = array->field_4;
    int left = At<int>(self, 0xcu);
    void* const block = Slot<Allocate4ea9b0Fn>(self, 0x4u)(self, count,
                                                            0x10u);
    ::nfs::StoreWord<void*>(self, 0x4u, block);
    array->field_8 = count;
    if (old == block) {
        return;
    }
    At<unsigned>(self, 0xcu) = 0;
    const unsigned char* from = old;
    for (; left > 0; --left, from += 0x14) {
        unsigned used = At<unsigned>(self, 0xcu);
        if (used >= array->field_8) {
            const unsigned next =
                Slot<Next4ea9b0Fn>(self, 0xcu)(self, used + 1);
            ::nfs::Named<Reserve4ea9b0Fn>(&::nfs::audio::Reserve_4ea9b0)(self, next);
        }
        unsigned* const to = reinterpret_cast<unsigned*>(
            array->field_4 + At<unsigned>(self, 0xcu) * 0x14);
        if (to != nullptr) {
            const unsigned* const source =
                reinterpret_cast<const unsigned*>(from);
            to[0] = source[0];
            to[1] = source[1];
            to[2] = source[2];
            to[3] = source[3];
            to[4] = source[4];
        }
        At<unsigned>(self, 0xcu) = At<unsigned>(self, 0xcu) + 1;
    }
    if (old != nullptr) {
        Slot<Free4ea9b0Fn>(self, 0x8u)(self, old, capacity);
    }
}

}  // namespace nfs::audio


namespace nfs::audio {
namespace {

}  // namespace

using Pitch4eb7d0Fn = int(unsigned cents);

// 0x004EB7D0, 104 bytes. Reads one 16-bit parameter of a mix shape: the
// word table +0x10 holds two per word, `index` odd taking the high half.
// Kinds 0, 2 and 4 answer its low 15 bits, kind 1 the pitch multiplier of
// the 16 bits (0x004EA620), kind 3 the 16 bits only while
// [[0x00911FA8]+0x24]+0x24 is set; anything else, or no table, is 0.
// Thiscall, `ret 0x8`.
int NFS_THISCALL Parameter_4eb7d0(void* self, int index, unsigned kind) {
    const int* const table = At<const int*>(self, 0x10u);
    if (table == nullptr) {
        return 0;
    }
    const unsigned word = static_cast<unsigned>(table[index >> 1]);
    const unsigned shift = (static_cast<unsigned>(index) & 1u) << 4;
    switch (kind) {
    case 0:
    case 2:
    case 4:
        return static_cast<int>((word >> shift) & 0x7fffu);
    case 1:
        return ::nfs::Named<::nfs::audio::PitchMultiplier_4ea620Fn>(&::nfs::audio::PitchMultiplier_4ea620)((word >> shift) &
                                                         0xffffu);
    case 3:
        if (At<void*>(At<void*>(NFS_OBJ(bss_00911FA8, .field_00), 0x24u), 0x24u) !=
            nullptr) {
            return static_cast<int>((word >> shift) & 0xffffu);
        }
        return 0;
    default:
        return 0;
    }
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {

}  // namespace

// 0x004EB880, 82 bytes. Picks an entry from the pool at +0xC
// (0x004E5770, thiscall, `ret 0x8`; +0x10 and the argument); a found one
// is bound to this object through its slot +0x14 (thiscall, one word),
// the count +0x2C grows and the entry is appended to the chain at +0x24
// (next at +0x4). The eax left behind is incidental. Thiscall, `ret 0x4`.
using Attach4eb880PickFn = void* NFS_THISCALL(void* pool, unsigned first,
                                              unsigned slot);
using Attach4eb880BindFn = void NFS_THISCALL(void* entry, void* owner);

void NFS_THISCALL Attach_4eb880(void* self, unsigned slot) {
    void* const entry = CodeAt<Attach4eb880PickFn>(0x004e5770u)(
        At<void*>(self, 0xc), At<unsigned>(self, 0x10), slot);
    if (entry == nullptr) {
        return;
    }
    Slot<Attach4eb880BindFn>(entry, 0x14)(entry, self);
    void* last = At<void*>(self, 0x24);
    At<int>(self, 0x2c) += 1;
    if (last == nullptr) {
        At<void*>(self, 0x24) = entry;
        return;
    }
    while (At<void*>(last, 0x4) != nullptr) {
        last = At<void*>(last, 0x4);
    }
    At<void*>(last, 0x4) = entry;
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004EBC10, 33 bytes. vtable 0x00898BBC slot 86. Update the car state
// (CSTATEMGR_CarState::UpdateParams, 0x004E6330, thiscall, `ret 0x4`) and,
// when the byte at 0x009142E5 is set, 0x004D98C0 (thiscall). thiscall,
// `ret 0x4`.
using Update4ebc10Fn = void NFS_THISCALL(void* self, void* params);
using Follow4ebc10Fn = void NFS_THISCALL(void* self);

void NFS_THISCALL Update_4ebc10(void* self, void* params) {
    ::nfs::CodeAt<Update4ebc10Fn>(0x004e6330u)(self, params);
    if (NFS_OBJ(bss_009142E5, .field_00) != 0u) {
        ::nfs::Named<Follow4ebc10Fn>(&::nfs::attrib::ReleaseNodeCollections_4d98c0)(self);
    }
}

}  // namespace nfs::audio

namespace nfs::audio {

}  // namespace nfs::audio


NFS_BIND_CODE(0x004ea0d0, nfs::audio::Envelope_4ea0d0);
NFS_DIAGNOSTIC_CODE(0x004ea0d0, nfs::audio::Envelope_4ea0d0);
NFS_BIND_CODE(0x004ea9b0, nfs::audio::Reserve_4ea9b0);
NFS_DIAGNOSTIC_CODE(0x004ea9b0, nfs::audio::Reserve_4ea9b0);
NFS_BIND_CODE(0x004eb7d0, nfs::audio::Parameter_4eb7d0);
NFS_DIAGNOSTIC_CODE(0x004eb7d0, nfs::audio::Parameter_4eb7d0);
NFS_BIND_CODE(0x004eb880, nfs::audio::Attach_4eb880);
NFS_DIAGNOSTIC_CODE(0x004eb880, nfs::audio::Attach_4eb880);
NFS_BIND_CODE(0x004ebc10, nfs::audio::Update_4ebc10);
NFS_DIAGNOSTIC_CODE(0x004ebc10, nfs::audio::Update_4ebc10);
