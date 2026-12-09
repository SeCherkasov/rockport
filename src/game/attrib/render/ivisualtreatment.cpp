#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/sim/cinematic_storage.h"
#include "game/attrib/instances/default_value.h"
#include "game/attrib/collections/collection_handle.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/render/ivisualtreatment.h"
#include "game/render/lighting/xbox360_environment.h"
#include "core/original_data/shared/objects.h"

namespace nfs::world {
float NFS_THISCALL VisualLookEffectTarget_Update(void* self);;
using VisualLookEffectTarget_UpdateFn = float NFS_THISCALL(void* self);;
}  // namespace nfs::world

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void NFS_THISCALL RecordNonZeroLevels(void* self);
}  // namespace nfs::math
namespace nfs::world {
long double NFS_THISCALL VisualLookEffect_UpdateActive(void* self, float time);
}  // namespace nfs::world



// IVisualTreatment, zWorld.obj.

// 0x0074BC20 -- the per-frame refresh of one envelope block, reached only from
// 0x0074C000, which hands it a pointer it never reads, a time value and a flag
// byte (`ret 0xC`, three stack slots; the first is dead in the body).
//
// The shape is: quantise the time to whole units, notice when that unit
// changed and retrigger through 0x0073E3E0, run eight channel helpers over the
// pair (1 - pulse, pulse), then sample four envelopes and fold their answers
// into +0x174, +0x178, +0x17C and +0x180 with two attribute-scaled clamps.
//
// Three things in it had to be read off the disassembly rather than assumed.
//
// * `+0x1D8` is one field written as a word and read as a float. The image
//   writes it as the immediate 0xBF800000 at 0x0074BC5B, writes it again from
//   an integer register at 0x0074BCBD, reads it with `fcomp` at 0x0074BC78 and
//   compares it with the same immediate as an integer at 0x0074BC89. That last
//   pair is the point: the "has this ever been set" test is a bit pattern
//   test, not `== -1.0f`. Both writes go through StoreWord; so do the four
//   zeroing writes at 0x0074BC61..0x0074BC70, whose targets 0x0073DBE0 reads
//   with `fld`.
//
// * Where the coprocessor narrows. 0x0073DBE0 ends in `fld [edx+0x48] /
//   fmul [edx+0x4] / ret 0x4` -- arithmetic and straight out -- so its answer
//   is a full-width st(0) value and it is declared `long double`. Three of the
//   four call sites narrow it at once (0x0074BCD9, 0x0074BDE1, 0x0074BE4D);
//   the fourth does not, and `fadd DWORD PTR [esi+0x174]` at 0x0074BE15 adds
//   the wide answer to the field before the single `fstp` rounds the sum.
//   Same for the two clamps: `fst DWORD PTR [esp+0x24]` at 0x0074BEC8 and
//   0x0074BF41 is `fst`, so the sign test at the next instruction sees the
//   wide product while the clamp reads the rounded copy back.
//
// * The masks. `test ah,0x44` with `jnp` (0x0074BCCD, 0x0074BDC7, 0x0074BE01,
//   0x0074BE3E) fires only on equal. `test ah,0x41` with `jne` (0x0074BC87,
//   0x0074BE9C, 0x0074BF17, 0x0074BF83, 0x0074BFAD) is a strict greater-than.
//   `test ah,0x5` with `jp` (0x0074BEF0, 0x0074BF65) is a strict less-than, so
//   the clamp keeps the product unless the ceiling is strictly below it.
//   `test ah,0x1` with `jne` (0x0074BFCC, 0x0074BFE8) is a plain `>=`.
//
// One deliberate difference. 0x007C4B80 is MSVC's `_ftol2`: the argument comes
// in on the register stack and the truncated 64-bit answer comes back in
// edx:eax. Neither end can be spelled in GCC, and the body needs only the low
// half, so `static_cast<int>` stands in for it. That is the same truncation
// toward zero the helper performs (it rounds to nearest with `fistp` and then
// corrects by one when the remainder has the wrong sign, 0x007C4BA3 onward);
// what it costs is one call `make calls` will see that the original makes and
// we do not.

namespace nfs::attrib {
namespace visual_look {

enum class VisualLookChannel : unsigned {
    BlackBloomCurve = 0x40,
    ColourBloomCurve = 0x80,
    BlackBloomIntensity = 0xdc,
    ColourBloomIntensity = 0xd0,
    ColourBloomTint = 0xc0,
    Desaturation = 0xd4,
    DetailMapCurve = 0,
    DetailMapIntensity = 0xd8,
};

template <VisualLookChannel Channel>
const float* NFS_THISCALL ReadChannel(const CollectionHandle* handle) {
    if (const float* profile =
            ::nfs::render::xbox360_environment::TryGetVisualLookOverrideAtOffset(
                *handle, static_cast<unsigned>(Channel))) return profile;
    return reinterpret_cast<const float*>(handle->base + static_cast<unsigned>(Channel));
}

const float* NFS_THISCALL ReadColourBloomCurve(const CollectionHandle* handle) {
    if (::nfs::render::xbox360_environment::ActiveGraphicsProfile() ==
        ::nfs::GraphicsProfile::Xbox360) {
        return ReadChannel<VisualLookChannel::BlackBloomCurve>(handle);
    }
    return ReadChannel<VisualLookChannel::ColourBloomCurve>(handle);
}

NFS_BIND_CODE(0x0073d970, ReadChannel<VisualLookChannel::BlackBloomCurve>);
NFS_DIAGNOSTIC_CODE(0x0073d970, ReadChannel<VisualLookChannel::BlackBloomCurve>);
NFS_BIND_CODE(0x0073d980, ReadChannel<VisualLookChannel::BlackBloomIntensity>);
NFS_DIAGNOSTIC_CODE(0x0073d980, ReadChannel<VisualLookChannel::BlackBloomIntensity>);
NFS_BIND_CODE(0x0073d990, ReadChannel<VisualLookChannel::ColourBloomCurve>);
NFS_DIAGNOSTIC_CODE(0x0073d990, ReadChannel<VisualLookChannel::ColourBloomCurve>);
NFS_BIND_CODE(0x0073d9a0, ReadChannel<VisualLookChannel::ColourBloomIntensity>);
NFS_DIAGNOSTIC_CODE(0x0073d9a0, ReadChannel<VisualLookChannel::ColourBloomIntensity>);
NFS_BIND_CODE(0x0073d9b0, ReadChannel<VisualLookChannel::ColourBloomTint>);
NFS_DIAGNOSTIC_CODE(0x0073d9b0, ReadChannel<VisualLookChannel::ColourBloomTint>);
NFS_BIND_CODE(0x0073d9c0, ReadChannel<VisualLookChannel::Desaturation>);
NFS_DIAGNOSTIC_CODE(0x0073d9c0, ReadChannel<VisualLookChannel::Desaturation>);
NFS_BIND_CODE(0x0073d9d0, ReadChannel<VisualLookChannel::DetailMapCurve>);
NFS_DIAGNOSTIC_CODE(0x0073d9d0, ReadChannel<VisualLookChannel::DetailMapCurve>);
NFS_BIND_CODE(0x0073d9e0, ReadChannel<VisualLookChannel::DetailMapIntensity>);
NFS_DIAGNOSTIC_CODE(0x0073d9e0, ReadChannel<VisualLookChannel::DetailMapIntensity>);

}  // namespace visual_look

namespace {

template <class T>
inline T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline long double Wide(float value) { return value; }

inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

// 0x0073E3E0: thiscall, bare `ret`, no stack arguments.
using RetriggerFn = void NFS_THISCALL(void* self);

// 0x0073DBE0: thiscall, `ret 0x4`. Ends on `fmul` before every `ret`, so the
// answer is full width.
using SampleFn = long double NFS_THISCALL(void* self, float when);

// 0x0073DCB0: thiscall, bare `ret` (the `push ecx` at its head is a local
// slot, taken back by `pop ecx`), no stack arguments.
using LevelFn = float NFS_THISCALL(void* self);

// 0x00454810: thiscall, `ret 0x8`. 0x006269B0: cdecl, one argument, answers a
// fixed pointer into 0x009205E0.

inline const float* Sample(void* holder) {
    const auto& handle = *static_cast<const CollectionHandle*>(At<void*>(holder, 0));
    const float* value =
        ::nfs::render::xbox360_environment::TryGetVisualEffectOverride(handle, 0xd0b003f4u);
    if (!value) value = static_cast<const float*>(handle.ValuePointer(0xd0b003f4u, 0u));
    if (value == nullptr) {
        value = static_cast<const float*>(DefaultValuePtr(4u));
    }
    return value;
}

}  // namespace

// 0x0074BC20, 992 bytes. thiscall, `ret 0xC`: the block arrives in ecx
// (`mov esi,ecx`) and there are three stack slots. The first is never read --
// no instruction in the body touches [esp+4] of the incoming frame -- so it is
// named and left alone.
void NFS_THISCALL IVisualTreatment_UpdateHeat(void* self, void* /*unused*/, float when,
                                 unsigned char engaged) {
    auto* const visual_treatment = static_cast<IVisualTreatment*>(self);
    unsigned char* const base = static_cast<unsigned char*>(self);

    const int units = static_cast<int>(when);
    const float stepped = Narrow(static_cast<long double>(units));

    if (Global<unsigned>(::nfs::sim::CinematicDirectorAddress()) != 0u) {
        void* const first = visual_treatment->field_1c0;
        visual_treatment->field_1e8 = 0xffffffffu;
        ::nfs::StoreWord(self, 0x1d8, 0xbf800000u);
        ::nfs::StoreWord(first, 0x4, 0u);
        ::nfs::StoreWord(first, 0x8, 0u);
        void* const second = visual_treatment->field_1c8;
        ::nfs::StoreWord(second, 0x4, 0u);
        ::nfs::StoreWord(second, 0x8, 0u);
    }

    bool retrigger = false;
    if (stepped > At<float>(self, 0x1d8) &&
        At<unsigned>(self, 0x1d8) != 0xbf800000u) {
        retrigger = true;
    } else if (visual_treatment->field_1e8 == 0u && engaged != 0u) {
        retrigger = true;
    }
    if (retrigger) {
        ::nfs::Named<RetriggerFn>(&::nfs::math::RecordNonZeroLevels)(self);
    }

    visual_treatment->field_1e8 = engaged;
    ::nfs::StoreWord(self, 0x1d8, stepped);

    void* const gate = visual_treatment->field_1c8;
    float pulse = 0.0f;
    if (At<float>(gate, 0x4) != Global<const float>(NFS_AT(sharedFloatZero))) {
        pulse = Narrow(::nfs::Named<SampleFn>(&::nfs::world::VisualLookEffect_UpdateActive)(gate, stepped));
    }
    const float rest = Narrow(Wide(Global<const float>(NFS_AT(sharedUnitAndBaseInterface))) - pulse);

    visual_look::AccumulatePlanarPair(visual_treatment,
        reinterpret_cast<float*>(base + 0x10), rest, pulse,
        visual_look::ReadChannel<visual_look::VisualLookChannel::BlackBloomCurve>);
    visual_look::AccumulatePlanarPair(visual_treatment,
        reinterpret_cast<float*>(base + 0x50), rest, pulse,
        visual_look::ReadColourBloomCurve);
    visual_look::AccumulateScalarPair(visual_treatment,
        reinterpret_cast<float*>(base + 0x90), rest, pulse,
        visual_look::ReadChannel<visual_look::VisualLookChannel::BlackBloomIntensity>);
    visual_look::AccumulateScalarPair(visual_treatment,
        reinterpret_cast<float*>(base + 0x94), rest, pulse,
        visual_look::ReadChannel<visual_look::VisualLookChannel::ColourBloomIntensity>);
    visual_look::AccumulateQuadPair(visual_treatment,
        reinterpret_cast<float*>(base + 0xa0), rest, pulse,
        visual_look::ReadChannel<visual_look::VisualLookChannel::ColourBloomTint>);
    visual_look::AccumulateScalarPair(visual_treatment,
        reinterpret_cast<float*>(base + 0x98), rest, pulse,
        visual_look::ReadChannel<visual_look::VisualLookChannel::Desaturation>);
    visual_look::AccumulatePlanarPair(visual_treatment,
        reinterpret_cast<float*>(base + 0xb0), rest, pulse,
        visual_look::ReadChannel<visual_look::VisualLookChannel::DetailMapCurve>);
    visual_look::AccumulateScalarPair(visual_treatment,
        reinterpret_cast<float*>(base + 0x170), rest, pulse,
        visual_look::ReadChannel<visual_look::VisualLookChannel::DetailMapIntensity>);

    void* const lead = visual_treatment->field_1c0;
    long double head = Wide(Global<const float>(NFS_AT(sharedFloatZero)));
    if (At<float>(lead, 0x4) != Global<const float>(NFS_AT(sharedFloatZero))) {
        head = ::nfs::Named<SampleFn>(&::nfs::world::VisualLookEffect_UpdateActive)(lead, At<float>(self, 0x1d8));
    }
    At<float>(self, 0x174) = Narrow(head);

    void* const trail = visual_treatment->field_1cc;
    long double tail = Wide(Global<const float>(NFS_AT(sharedFloatZero)));
    if (At<float>(trail, 0x4) != Global<const float>(NFS_AT(sharedFloatZero))) {
        tail = ::nfs::Named<SampleFn>(&::nfs::world::VisualLookEffect_UpdateActive)(trail, At<float>(self, 0x1d8));
    }
    At<float>(self, 0x174) = Narrow(tail + At<float>(self, 0x174));

    void* const spare = visual_treatment->field_1c4;
    float extra = 0.0f;
    if (At<float>(spare, 0x4) != Global<const float>(NFS_AT(sharedFloatZero))) {
        extra = Narrow(
            ::nfs::Named<SampleFn>(&::nfs::world::VisualLookEffect_UpdateActive)(spare, At<float>(self, 0x1d8)));
    }

    At<float>(self, 0x17c) =
        Narrow(::nfs::Named<::nfs::world::VisualLookEffectTarget_UpdateFn>(&::nfs::world::VisualLookEffectTarget_Update)(visual_treatment->field_1d0));
    const float other =
        Narrow(::nfs::Named<::nfs::world::VisualLookEffectTarget_UpdateFn>(&::nfs::world::VisualLookEffectTarget_Update)(visual_treatment->field_1d4));

    float low = 0.0f;
    float high = 0.0f;
    if (At<float>(self, 0x17c) > Global<const float>(NFS_AT(sharedFloatZero))) {
        const float* const scale = Sample(visual_treatment->field_1d0);
        const long double wide = Wide(At<float>(self, 0x17c)) * (*scale);
        const float product = Narrow(wide);
        if (wide > Global<const float>(NFS_AT(sharedFloatZero))) {
            low = Global<const float>(NFS_AT(sharedUnitAndBaseInterface)) < product
                      ? Global<const float>(NFS_AT(sharedUnitAndBaseInterface))
                      : product;
        } else {
            low = Global<const float>(NFS_AT(sharedFloatZero));
        }
    }

    ::nfs::StoreWord(self, 0x180, 0u);
    if (other > Global<const float>(NFS_AT(sharedFloatZero))) {
        const float* const scale = Sample(visual_treatment->field_1d4);
        const long double wide = Wide(other) * (*scale);
        const float product = Narrow(wide);
        if (wide > Global<const float>(NFS_AT(sharedFloatZero))) {
            high = Global<const float>(NFS_AT(earlySharedFloatTwo)) < product
                       ? Global<const float>(NFS_AT(earlySharedFloatTwo))
                       : product;
        } else {
            high = Global<const float>(NFS_AT(sharedFloatZero));
        }
        ::nfs::StoreWord(self, 0x180, high);
    }

    float best = high > low ? high : low;
    if (extra > best) {
        best = extra;
    }
    At<float>(self, 0x178) = best;

    if (At<float>(self, 0x1dc) >= Global<const float>(NFS_AT(sharedFloatZero))) {
        ::nfs::StoreWord(base + 0x98, 0, At<unsigned>(self, 0x1dc));
    }
    if (At<float>(self, 0x1e0) >= Global<const float>(NFS_AT(sharedFloatZero))) {
        ::nfs::StoreWord(base + 0x94, 0, At<unsigned>(self, 0x1e0));
    }
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0074bc20, nfs::attrib::IVisualTreatment_UpdateHeat);
NFS_DIAGNOSTIC_CODE(0x0074bc20, nfs::attrib::IVisualTreatment_UpdateHeat);
