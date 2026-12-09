#include "core/original_data/shared/shared_numeric_constants.h"
// The wheel-building half of the suspension behaviours of
// zPhysicsBehaviors.obj: five bodies that make four tires and place them.
//
//   0x0069F6F0  SuspensionSimple::CreateTires
//   0x0069E290  SuspensionRacer::CreateTires
//   Traffic construction reuses the wheel stages through CreateWheels.
//   Trailer construction reuses the wheel stages through CreateWheels.
//   Spline construction reuses the wheel stages through CreateWheels.
//
// They live in one file because the placement that ends all five is the same
// forty instructions with five offsets changed, and it is the one part of
// this work that is easy to get wrong in a way nothing but the game will
// show. The first two are separate functions in the image; in the other
// three MSVC wrote the same code inside the constructor, which is why the
// helper here is always_inline and the constructors call it rather than
// calling each other.
//
// Two things about the placement are not what they look like, and both are
// visible only in the disassembler:
//
//   * the front half-track is narrowed (`fstp [esp+0x10]` at 0x0069F7F9 and
//     its four twins) and read back narrow at both of its uses, while the
//     rear one never leaves the coprocessor -- it is multiplied straight out
//     of st(1) at 0x0069F871 and out of st(2) after the `fxch` at 0x0069F8B6.
//     So the first is a rounded float and the second is wide, and writing
//     both the same way rounds one of them where the original does not.
//
//   * the word at +0x64 of the body goes into the front pair of tires as a
//     word (`mov edx,[eax+0x64]` at 0x0069F809 and `mov [eax+0x8],ecx` at
//     0x0069F85C) and is read as a number only for the rear pair. A
//     signalling pattern copied through the coprocessor comes out quiet, so
//     the word copy stays a word copy here.
//
// The offsets that differ between the five are template parameters, and each
// of them is read off the disassembly of its own body:
//
//   body        array   block   tire ctor   handle  other   info
//   Simple      0x12C   0x120   0x0068FF00  0xAC    0x98    0xC8
//   Racer       0x1B4   0x140   0x0069D970  0x98    0xAC    0xC8
//   Traffic     0x0FC   0x10C   0x0068F650  0x90    0xA4    0xC0
//   Trailer     0x0F4   0x10C   0x00690560  0x90    0xA4    0xC0
//   Spline      0x180   0x0E8   0x00690CC0  0x98    --      0xB4
//
// The record the half-tracks come from is always the handle plus eight --
// `mov ecx,[esi+0xb4]` against `lea ebp,[esi+0xac]` in Simple, and so on in
// the other four -- so it is derived rather than passed.
//
// Each tire uses the native constructor entry of its own layout.
//
// Construction owners retain their native cleanup credits around these stages.
// Their allocation callbacks arm before construction and disarm after the
// wheel is published; the numerical stages here remain shared.

#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/car/suspension/suspension_tire_construction.h"
#include "game/memory/legacy/memory.h"
#include "game/car/suspension/suspensionracer_tire.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/car/suspension/suspension_base.h"
#include "game/car/suspension/suspensionspline.h"
#include "game/car/suspension/suspensiontrailer.h"
#include "game/car/suspension/suspensiontraffic.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/pools/fast_memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
void* NFS_THISCALL SortedInsert8(void* self, unsigned key, const void* value);
}  // namespace nfs::stl



namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

void* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline long double Wide(float value) { return value; }

void* const* VtableOf(void* object) {
    return *reinterpret_cast<void* const* const*>(object);
}

// The fixed pool allocator at 0x005D29D0 takes two words and returns with ret 8.
// 0x0066BEE0, ours (math/scalar.cpp, CombineTableEntries). Cdecl, two stack
// arguments, bare `ret`; the second is a byte and the original pushes a word
// whose upper three bytes it never sets.
using DiameterFn = float(void* handle, unsigned char front);
// Slot 0x54 of the owner's table: thiscall, no stack argument, answers the
// object the placement comes from. Slot 0x4C of that object: thiscall, one
// stack argument, `ret 0x4`, filling three words of the caller's frame.
using SourceFn = void* NFS_THISCALL(void* self);
using PlaceFn = void NFS_THISCALL(void* self, float* placement);
// The accessors of attrib/refkeys.cpp. Stdcall, two stack arguments,
// `ret 0x8`; the ecx every call site sets is overwritten unread.
using RefKeyFn = unsigned NFS_STDCALL(void* owner, int index);
// The binds of attrib/bind.cpp. Thiscall, one stack argument, `ret 0x4`.
using BindByKeyFn = void* NFS_THISCALL(void* handle, unsigned collection_key);
// 0x005D59F0, ours (stl/sortedmap.cpp, SortedFindValue8). Thiscall, one
// stack argument, `ret 0x4`; keyed by the routine that services the entry.
using FindValueFn = void* NFS_THISCALL(void* map, unsigned key);
// 0x005D7930, ours (stl/sortedmap.cpp, SortedInsert8). Thiscall, two stack
// arguments, `ret 0x8`.
using InsertFn = void* NFS_THISCALL(void* map, unsigned key,
                                    const void* value);

constexpr auto kFastMem = NFS_DATA_LOCATION(fastMemoryPool);

// 0x00890D60 is 0.001, 0x00891068 is -0.5 and 0x008933D4 is 0.5.
constexpr auto kMilli = NFS_DATA_LOCATION(earlySharedFloat0p001);
constexpr auto kLeft = NFS_DATA_LOCATION(sharedFloatNegativeHalf);
constexpr auto kRight = NFS_DATA_LOCATION(sharedGeneralHalf);

void* Pool() { return reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kFastMem)); }

inline void* OwnerMap(void* self) {
    return At<void*>(At<void*>(self, 0x34), 0x04);
}

template <class Tire>
void ReleaseTireAttributes(Tire* tire) {
    attrib::HandleRelease(&tire->wheel.surfaceAttributes);
}

void ReleaseTireAttributes(SuspensionRacer_Tire* tire) {
    attrib::HandleRelease(&tire->surfaceAttributes);
}

template <class Tire>
void ReturnTireStorage(Tire* tire) {
    memory::FastMem::Global().Free(tire, sizeof(Tire), nullptr);
}

template <class Tire>
Tire* __attribute__((noipa, force_align_arg_pointer)) DeletePooledTire(
    Tire* tire, const volatile unsigned char* flags) {
    ReleaseTireAttributes(tire);
    if ((*flags & 1u) != 0 && tire != nullptr) {
        ReturnTireStorage(tire);
    }
    return tire;
}

// The four tires. `Replace` is on where the slots may already hold one --
// the two CreateTires bodies, which are called again on a rebind; the three
// constructors reach fields that were cleared moments before and the
// original does not look at them.
template <class Tire, unsigned Array, unsigned Handle, unsigned Other, bool Replace>
__attribute__((always_inline)) inline void BuildTires(
    void* self, void* context = nullptr,
    void (*allocationChanged)(void*, void*, bool) = nullptr) {
    unsigned char* cursor = &At<unsigned char>(self, Array);
    for (int index = 0; index < 4; ++index) {
        if constexpr (Replace) {
            auto* const standing = static_cast<Tire*>(*reinterpret_cast<void**>(cursor));
            if (standing != nullptr) {
                ReleaseTireAttributes(standing);
                ReturnTireStorage(standing);
            }
        }

        const float diameter = ::nfs::CodeAt<DiameterFn>(0x0066bee0u)(
            Bytes(self, Handle),
            static_cast<unsigned char>(index < 2 ? 1 : 0));

        void* tire = ::nfs::memory::FastMemAlloc(static_cast<::nfs::memory::FastMem*>(Pool()), sizeof(Tire), nullptr);
        if (allocationChanged != nullptr) {
            allocationChanged(context, tire, false);
        }
        if (tire != nullptr) {
            tire = Tire::ConstructEntry(
                tire, diameter * Constant(NFS_LOCATION_ADDRESS(kRight)), index,
                reinterpret_cast<unsigned>(Bytes(self, Handle)),
                reinterpret_cast<unsigned>(Bytes(self, Other)));
        }
        *reinterpret_cast<void**>(cursor) = tire;
        if (allocationChanged != nullptr) {
            allocationChanged(context, tire, true);
        }
        cursor += 4;
    }
}

// Spline's loop, which hands its tire constructor the radius alone.
template <class Tire, unsigned Array, unsigned Handle>
__attribute__((always_inline)) inline void BuildPlainTires(
    void* self, void* context,
    void (*allocationChanged)(void*, void*, bool)) {
    unsigned char* cursor = &At<unsigned char>(self, Array);
    for (int index = 0; index < 4; ++index) {
        const float diameter = ::nfs::CodeAt<DiameterFn>(0x0066bee0u)(
            Bytes(self, Handle),
            static_cast<unsigned char>(index < 2 ? 1 : 0));

        void* tire = ::nfs::memory::FastMemAlloc(static_cast<::nfs::memory::FastMem*>(Pool()), sizeof(Tire), nullptr);
        allocationChanged(context, tire, false);
        if (tire != nullptr) {
            tire = Tire::ConstructEntry(
                tire, diameter * Constant(NFS_LOCATION_ADDRESS(kRight)));
        }
        *reinterpret_cast<void**>(cursor) = tire;
        allocationChanged(context, tire, true);
        cursor += 4;
    }
}

// The placement. Four places, three words each at +0x6C of the tire.
template <unsigned Array, unsigned Handle, unsigned Info>
__attribute__((always_inline)) inline void PlaceTires(void* self) {
    void* const owner = At<void*>(self, 0x34u);
    void* const source =
        reinterpret_cast<SourceFn*>(VtableOf(owner)[0x54 / 4])(owner);
    float placement[3];
    reinterpret_cast<PlaceFn*>(VtableOf(source)[0x4c / 4])(source, placement);

    void* const record = At<void*>(self, Handle + 8u);
    void* const info = At<void*>(self, Info);

    volatile float frontSlot = At<float>(info, 0x20u) -
                               At<float>(record, 0x40u) * Constant(NFS_LOCATION_ADDRESS(kMilli));
    const float front = frontSlot;
    const long double rear = At<float>(info, 0x24u) -
                             Wide(At<float>(record, 0x44u)) * Constant(NFS_LOCATION_ADDRESS(kMilli));

    const unsigned lengthBits = At<unsigned>(info, 0x64u);
    float length;
    __builtin_memcpy(&length, &lengthBits, sizeof length);
    volatile float backSlot = length - At<float>(info, 0x54u);
    const float back = backSlot;
    const float drop = -placement[1];

    void* const frontLeft = Bytes(At<void*>(self, Array), 0x6cu);
    At<float>(frontLeft, 0x0u) = front * Constant(NFS_LOCATION_ADDRESS(kLeft));
    At<float>(frontLeft, 0x4u) = drop;
    __builtin_memcpy(Bytes(frontLeft, 0x8u), &lengthBits, sizeof lengthBits);

    void* const frontRight = Bytes(At<void*>(self, Array + 4u), 0x6cu);
    At<float>(frontRight, 0x0u) = front * Constant(NFS_LOCATION_ADDRESS(kRight));
    At<float>(frontRight, 0x4u) = drop;
    __builtin_memcpy(Bytes(frontRight, 0x8u), &lengthBits, sizeof lengthBits);

    void* const rearLeft = Bytes(At<void*>(self, Array + 8u), 0x6cu);
    At<float>(rearLeft, 0x0u) = static_cast<float>(rear * Constant(NFS_LOCATION_ADDRESS(kLeft)));
    At<float>(rearLeft, 0x4u) = drop;
    At<float>(rearLeft, 0x8u) = back;

    void* const rearRight = Bytes(At<void*>(self, Array + 12u), 0x6cu);
    At<float>(rearRight, 0x0u) = static_cast<float>(rear * Constant(NFS_LOCATION_ADDRESS(kRight)));
    At<float>(rearRight, 0x4u) = drop;
    At<float>(rearRight, 0x8u) = back;
}

}  // namespace

// The original entry takes ECX and a caller-owned flags word. Release the
// handle before reading its low byte, and return the full tire pointer in EAX.
template <class Tire>
Tire* NFS_THISCALL __attribute__((naked, noipa)) DeleteTireEntry(Tire*, unsigned) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        "pushl %%ecx\n\t"
        "call %c0\n\t"
        "addl $8, %%esp\n\t"
        "ret $4\n\t"
        :: "i"(&DeletePooledTire<Tire>) : "memory");
}

// 0x0069F6F0. Thiscall, no stack argument, bare `ret` at 0x0069F8FB. The
// answer is whatever the last `mov eax,[esi+0x138]` left in eax and no
// caller reads it, so this is void.
void NFS_THISCALL SuspensionSimple_CreateTires(void* self) {
    BuildTires<SuspensionSimple_Tire, 0x12cu, 0xacu, 0x98u, true>(self);
    PlaceTires<0x12cu, 0xacu, 0xc8u>(self);
}

// 0x0069E290. The same, with `setb` where the other has `setl` -- the index
// runs 0..3 and the two agree.
void NFS_THISCALL SuspensionRacer_CreateTires(void* self) {
    BuildTires<SuspensionRacer_Tire, 0x1b4u, 0x98u, 0xacu, true>(self);
    PlaceTires<0x1b4u, 0x98u, 0xc8u>(self);
}

// The constructor owns the allocation credit; reuse the accepted wheel numerics.
void SuspensionTraffic::CreateWheels(
    void* context, void (*allocationChanged)(void*, void*, bool)) {
    BuildTires<SuspensionTraffic_Tire, 0xfcu, 0x90u, 0xa4u, false>(
        this, context, allocationChanged);
    PlaceTires<0xfcu, 0x90u, 0xc0u>(this);
}

// Trailer construction owns its pending allocation credit.
void SuspensionTrailer::CreateWheels(
    void* context, void (*allocationChanged)(void*, void*, bool)) {
    BuildTires<SuspensionTrailer_Tire, 0xf4u, 0x90u, 0xa4u, false>(
        this, context, allocationChanged);
    PlaceTires<0xf4u, 0x90u, 0xc0u>(this);
}

// Spline construction owns the pending plain-wheel allocation credit.
void SuspensionSpline::CreateWheels(
    void* context, void (*allocationChanged)(void*, void*, bool)) {
    BuildPlainTires<SuspensionSpline_Tire, 0x180u, 0x98u>(
        this, context, allocationChanged);
    PlaceTires<0x180u, 0x98u, 0xb4u>(this);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0069f6f0, nfs::car::SuspensionSimple_CreateTires);
NFS_DIAGNOSTIC_CODE(0x0069f6f0, nfs::car::SuspensionSimple_CreateTires);
NFS_BIND_CODE(0x0069e290, nfs::car::SuspensionRacer_CreateTires);
NFS_DIAGNOSTIC_CODE(0x0069e290, nfs::car::SuspensionRacer_CreateTires);

NFS_BIND_CODE(0x0069e260, nfs::car::DeleteTireEntry<nfs::car::SuspensionRacer_Tire>);
NFS_DIAGNOSTIC_CODE(0x0069e260, nfs::car::DeleteTireEntry<nfs::car::SuspensionRacer_Tire>);

NFS_BIND_CODE(0x0069ed60, nfs::car::DeleteTireEntry<nfs::car::SuspensionTraffic_Tire>);
NFS_DIAGNOSTIC_CODE(0x0069ed60, nfs::car::DeleteTireEntry<nfs::car::SuspensionTraffic_Tire>);

NFS_BIND_CODE(0x0069f6c0, nfs::car::DeleteTireEntry<nfs::car::SuspensionSimple_Tire>);
NFS_DIAGNOSTIC_CODE(0x0069f6c0, nfs::car::DeleteTireEntry<nfs::car::SuspensionSimple_Tire>);

NFS_BIND_CODE(0x0069fe20, nfs::car::DeleteTireEntry<nfs::car::SuspensionTrailer_Tire>);
NFS_DIAGNOSTIC_CODE(0x0069fe20, nfs::car::DeleteTireEntry<nfs::car::SuspensionTrailer_Tire>);

NFS_BIND_CODE(0x006a0040, nfs::car::DeleteTireEntry<nfs::car::SuspensionSpline_Tire>);
NFS_DIAGNOSTIC_CODE(0x006a0040, nfs::car::DeleteTireEntry<nfs::car::SuspensionSpline_Tire>);
