#include "core/original_data/shared/shared_numeric_constants.h"
// 0x004C7650 -- constructor of the sound-state object whose later life is in
// soundstate.cpp.
//
// The object is the same one Configure_4afd70 (0x004AFD70) and
// LoadName_4afe40 (0x004AFE40) work on, and the evidence is the fields, not
// the address: +0x80 takes the word at 0x00925AE8, +0xD4 takes a scalar
// clamped to 0..1 and scaled by the 127.0f at 0x00896AB4 through _ftol, and
// +0xEC / +0xF8 / +0xFC are the flag word, the name and its byte that
// LoadName_4afe40 sets. Three of the callees are already ours in that same
// band. The existing observed record is Sound_CollisionEvent; initialization
// belongs to that owner, without claiming a complete object extent.
//
// What it builds, in order:
//
//   0x004C7676  the base constructor, given the same source
//   0x004C767B  the vtable, 0x00897098
//   0x004C7681  +0x80 from the global at 0x00925AE8
//   0x004C768C  source[0..2] into +0x90..+0x98 and again into +0xA0..+0xA8
//   0x004C76D3  source[4..6] into +0xC0..+0xC8
//   0x004C7702  +0xD0 = 0x7FFF, +0xD4 and +0xD8 cleared
//   0x004C7718  the sub-object at +0xDC initialised, and keyed from +0x50
//   0x004C772A  the flag word and the name fields cleared, +0xF4 set to 1
//   0x004C7781  the flag word OR-ed with one bit per attribute of the
//               handle at +0x60, plus bit 0 for an anchored owner
//   0x004C77F3  +0xD4 from the scalar at +0x40
//   0x004C784E  the name loaded, by one of two routes
//
// Convention: `this` arrives in ecx (`mov esi,ecx` at 0x004C766F) and the
// body ends on `ret 0x8` at 0x004C78B2 -- thiscall with two stack arguments.
// The first is the source, read at 0x004C766B; the second is a byte selector,
// compared against 1 at 0x004C784E. The answer is `this` (`mov eax,esi` at
// 0x004C78A4).
//
// Note that the first argument's slot doubles as scratch once its value is in
// edi -- the stores at 0x004C76A4, 0x004C76C8, 0x004C76FE and 0x004C778A all
// land there -- so the slot being written is not the argument being read.
//
// The SEH frame (0x004C7650..0x004C765E, the state byte at 0x004C7725,
// 0x004C76F4, 0x004C7866, 0x004C7886 and 0x004C7894, the unregistration at
// 0x004C78A8) is scaffolding of the C++ exception machinery -- it releases
// the copied handle when a throw crosses the tail -- and has no source form;
// the module is built -fno-exceptions and both ordinary routes release the
// handle themselves.

#include "game/time/published_clock_ticks.h"
#include "game/audio/legacy/sound_audioevent.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/attrib/legacy/sound_collisionevent.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
CollectionHandle* NFS_THISCALL HandleCopy(CollectionHandle* self, const CollectionHandle* other);
void NFS_THISCALL HandleRelease(CollectionHandle* self);
void* DefaultValuePtr(unsigned);
void* NFS_THISCALL GetValuePtr(void* owner, unsigned key, int index);
}  // namespace nfs::attrib
namespace nfs::audio {
int Sound_GetCollisionDescription(void* record);
void NFS_THISCALL LoadName_4afe40(void* self, void* owner);
}  // namespace nfs::audio
namespace nfs::sweep24 {
bool Sound_IsPrimaryTarget(int owner);
}  // namespace nfs::sweep24



namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// Read where the original reads, at the point it reads: 0x004C77FE,
// 0x004C780F and 0x004C7828.
float Constant(unsigned address) {
    return *::nfs::OpaqueAt<const float>(address);
}

constexpr auto kOne = NFS_DATA_LOCATION(sharedUnitAndBaseInterface);  // 1.0f
constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);  // 0.0f
constexpr auto kScale = NFS_DATA_LOCATION(sharedSignedByteMaximum);  // 127.0f

constexpr auto kVtable = NFS_DATA_LOCATION(rdata_00896FA8, 0xf0);
constexpr auto kSharedWord = NFS_DATA_LOCATION(publishedWorldClockTicks);

// The attribute whose presence sets the flag bits, and the record size the
// lookup falls back on. 0x004AB680 is ValueCount<0x09925106>, so the key and
// the counter agree by construction.
constexpr unsigned kFlagKey        = 0x09925106u;
constexpr unsigned kFlagRecordSize = 0x10u;

// The handle the flags are read through, and its collection word.
constexpr unsigned kHandleAt = 0x60u;

// Fields of the object itself.
constexpr unsigned kVectorAAt   = 0x90u;
constexpr unsigned kVectorBAt   = 0xa0u;
constexpr unsigned kVectorCAt   = 0xc0u;
constexpr unsigned kSubObjectAt = 0xdcu;
constexpr unsigned kScalarAt    = 0x40u;

using InitSubFn       = void NFS_THISCALL(void*, unsigned);
using KeySubFn        = void NFS_THISCALL(void*, unsigned);
using CountFn         = unsigned NFS_THISCALL(::nfs::attrib::CollectionHandle*);
using GetValueFn      = void* NFS_THISCALL(void*, unsigned, int);
using DefaultValueFn  = void*(unsigned);
using FlagForKeyFn    = int(void*);
using AnchoredFn      = bool(int);
using CopyHandleFn    = ::nfs::attrib::CollectionHandle* NFS_THISCALL(
    ::nfs::attrib::CollectionHandle*,
    const ::nfs::attrib::CollectionHandle*);
using LoadNameFn      = void NFS_THISCALL(void*, void*);
using ReleaseFn       = void NFS_THISCALL(::nfs::attrib::CollectionHandle*);

// One triple. The first two components travel through the coprocessor and
// the third through a plain move, which is not a distinction without a
// difference: fld/fstp turns a signalling NaN quiet and a move does not.
// 0x004C768C, 0x004C76AE and 0x004C76D3 all have this shape.
void CopyTriple(void* self, unsigned destination, const void* source,
                unsigned origin) {
    At<float>(self, destination) = At<float>(source, origin);
    At<float>(self, destination + 4) = At<float>(source, origin + 4);
    At<unsigned>(self, destination + 8) = At<unsigned>(source, origin + 8);
}

}  // namespace

unsigned Sound_CollisionEvent::InitializeEventState(
    Sound_CollisionEvent* event, const void* source) {
    void* const self = event;
    auto* const collisionevent = event;
    ::nfs::audio::Sound_AudioEvent::ConstructEntry(
        reinterpret_cast<::nfs::audio::Sound_AudioEvent*>(self), source);

    collisionevent->field_0 = NFS_LOCATION_ADDRESS(kVtable);
    collisionevent->field_80 = Global<unsigned>(NFS_LOCATION_ADDRESS(kSharedWord));

    // 0x004C768C. The same triple lands twice, at +0x90 and again at +0xA0;
    // the original reads the source afresh for the second copy.
    CopyTriple(self, kVectorAAt, source, 0x0);
    CopyTriple(self, kVectorBAt, source, 0x0);
    CopyTriple(self, kVectorCAt, source, 0x10);

    collisionevent->field_d0 = 0x7fffu;
    collisionevent->field_d4 = 0;
    collisionevent->field_d8 = 0;

    void* const sub = static_cast<unsigned char*>(self) + kSubObjectAt;
    ::nfs::CodeAt<InitSubFn>(0x00786940u)(sub, 0);

    collisionevent->field_ec = 0;
    collisionevent->field_f0 = 0;
    collisionevent->field_f4 = 1;
    collisionevent->field_f8 = 0;
    collisionevent->field_fc = 0;

    // 0x004C771D. Both owner words are published whether or not the first is
    // there; only the keying of the sub-object is guarded.
    const unsigned owner = collisionevent->field_50;
    collisionevent->field_104 = owner;
    collisionevent->field_108 = collisionevent->field_54;
    if (owner != 0) {
        ::nfs::CodeAt<KeySubFn>(0x007869c0u)(sub, owner);
    }

    return owner;
}

void Sound_CollisionEvent::AccumulateEventFlags(
    Sound_CollisionEvent* event, CollectionHandle* bound, unsigned owner) {
    auto* const collisionevent = event;
    // 0x004C7781. One flag bit per attribute of the bound collection.
    const unsigned count = ::nfs::CodeAt<CountFn>(0x004ab680u)(bound);
    for (unsigned index = 0; index < count; ++index) {
        void* record =
            ::nfs::Named<GetValueFn>(&::nfs::attrib::GetValuePtr)(bound, kFlagKey,
                                                   static_cast<int>(index));
        if (record == nullptr) {
            record = ::nfs::Named<DefaultValueFn>(&::nfs::attrib::DefaultValuePtr)(
                kFlagRecordSize);
        }
        collisionevent->field_ec |=
            static_cast<unsigned>(
                ::nfs::Named<FlagForKeyFn>(&::nfs::audio::Sound_GetCollisionDescription)(record));
    }

    // 0x004C77CB. Short-circuit: the second owner is only asked about when
    // the first does not answer.
    if (::nfs::Named<AnchoredFn>(&::nfs::sweep24::Sound_IsPrimaryTarget)(static_cast<int>(owner)) ||
        ::nfs::Named<AnchoredFn>(&::nfs::sweep24::Sound_IsPrimaryTarget)(
            static_cast<int>(collisionevent->field_54))) {
        collisionevent->field_ec |= 1u;
    }

}

Sound_CollisionEvent* NFS_THISCALL Sound_CollisionEvent::Initialize(
    Sound_CollisionEvent* event, const void* source, unsigned char mode) {
    void* const self = event;
    auto* const collisionevent = event;
    const unsigned owner = InitializeEventState(event, source);

    // 0x004C7766. Two refusals in a row, and neither releases anything --
    // the handle below has not been copied yet.
    if (collisionevent->field_e0 == 0) {
        return event;
    }
    CollectionHandle* const bound = reinterpret_cast<CollectionHandle*>(
        static_cast<unsigned char*>(self) + kHandleAt);
    if (bound->collection == nullptr) {
        return event;
    }

    AccumulateEventFlags(event, bound, owner);

    // 0x004C77F3. The scalar at +0x40 is held as a word and reinterpreted
    // here, exactly as Configure_4afd70 does with the one it is handed.
    // The upper test is `test ah,0x5` with `jp` at 0x004C7809, so an
    // unordered value goes to the limit along with everything not below it;
    // the lower test is `test ah,0x41` with `jne` at 0x004C781E, which is ZF
    // and therefore replaces only what is strictly below zero. The `else`
    // is unreachable for a NaN, so the two spellings agree.
    long double folded = __builtin_bit_cast(float, At<unsigned>(self,
                                                                kScalarAt));
    const float one = Constant(NFS_LOCATION_ADDRESS(kOne));
    const float zero = Constant(NFS_LOCATION_ADDRESS(kZero));
    if (!(folded < one)) {
        folded = one;
    } else if (zero > folded) {
        folded = zero;
    }
    const int scaled =
        static_cast<int>(static_cast<long long>(folded * Constant(NFS_LOCATION_ADDRESS(kScale))));
    collisionevent->field_d4 = scaled;

    // 0x004C7833. Both bits together, and only then the floor on the scale.
    const unsigned flags = collisionevent->field_ec;
    if ((flags & 2u) != 0 && (flags & 4u) != 0 && scaled < 10) {
        return event;
    }

    // 0x004C784E. The handle is copied so that the name lookup holds its own
    // reference; both routes take the copy and both release it.
    CollectionHandle local;
    ::nfs::Named<CopyHandleFn>(&::nfs::attrib::HandleCopy)(&local, bound);
    if (mode == 1) {
        InitializeImpact(event, &local);
    } else {
        ::nfs::Named<LoadNameFn>(&::nfs::audio::LoadName_4afe40)(self, &local);
    }
    ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(&local);
    return event;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x004c7650, nfs::attrib::Sound_CollisionEvent::Initialize);
NFS_DIAGNOSTIC_CODE(0x004c7650, nfs::attrib::Sound_CollisionEvent::Initialize);
