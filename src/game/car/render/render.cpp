#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/frontend/original_data/frontend_preset_car_ring.h"
#include "game/world/original_data/world_object_slots.h"
#include "game/car/render/cop_light_flicker_tuning.h"
#include "game/car/render/preset_car_catalog.h"
#include "game/text/game_language.h"
#include "game/render/particles/emittergroup.h"
#include "game/render/models/scene_model.h"
#include "game/memory/byte_memory.h"
#include "game/math/geometry/convex_hull_sweep.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/world/vehicles/carrenderinfo.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::math {
void* eMulVector3(void* result, const void* matrix, const void* vector);;
using eMulVector3Fn = void*(void* result, const void* matrix, const void* vector);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// Plain leaves and near-leaves from 0x00737400..0x0073A600, the block that
// sits between the car-record tables and the world attachment code.
//
// Remaining record and transform utilities. Part rows, visibility-grid words
// and glass selections live in car_part_grid.cpp.

// Everything that is reached from here and is already ours is called by name;
// the declarations below are copied from the definitions so that a signature
// drifting apart becomes a build error instead of a wrong call.

namespace nfs::attrib {
void* DefaultValuePtr(unsigned size);
void* NFS_THISCALL GetValuePtr(void* owner, unsigned key, int index);
}  // namespace nfs::attrib

namespace nfs::math {
float SineOfRadians(float radians);
}  // namespace nfs::math

namespace nfs::render {
}  // namespace nfs::render

namespace nfs::stl {
void* NFS_THISCALL RingNodeAt_45d380(void* head, unsigned count);
unsigned NFS_THISCALL RingPositionOf(const void* self, const void* node);
}  // namespace nfs::stl

namespace nfs::str {
unsigned Hash(const char* text);
unsigned HashSeeded(const char* text, unsigned seed);
}  // namespace nfs::str

namespace nfs::render {
}  // namespace nfs::render

namespace nfs::math {
void CopyMatrix4x4_444fe0(void* destination, const void* source);
}  // namespace nfs::math

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

unsigned char* PtrAt(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x006BD920 and 0x006BD940 -- two 21-byte relays that shuffle three
// pointers and jump into the CRT-level routine at 0x007E7D64 / 0x007E7D6A.
// Neither is ours, and both want their vector and matrix aligned.

// 0x00503400, cdecl with three arguments: the texture record for a name hash
// (GetTextureInfo in the reference map). Ours (render/unassigntexturedata.cpp).
using SurfaceFn = void*(void* surface, unsigned first, unsigned second);

// 0x00506AF0, thiscall with one stack argument: link a node into the list at
// 0x00917400 and hand its key to 0x005014C0.

}  // namespace

// ------------------------------------------------------------- flag word --

// 0x007374F0. Put the truth of the argument into the low two bits of the
// word at +0x00, keeping the pointer in the rest. The answer left in eax is
// the bit, not the word.
unsigned NFS_THISCALL SetFlagFromValue_7374f0(void* self, unsigned value) {
    const unsigned bit = value != 0 ? 1u : 0u;
    At<unsigned>(self, 0) = (At<unsigned>(self, 0) & 0xfffffffcu) | bit;
    return bit;
}

// 0x00737520. The other half: keep the low bit and take the pointer from the
// argument. The answer is the stored word.
unsigned NFS_THISCALL SetPointerKeepBit_737520(void* self, unsigned value) {
    const unsigned word = (At<unsigned>(self, 0) & 1u) | value;
    At<unsigned>(self, 0) = word;
    return word;
}

// 0x00737530. `neg/sbb/inc` is the compiler's `== 0`: true when the word at
// +0x00 carries no pointer.
int NFS_THISCALL IsPointerClear_737530(void* self) {
    return (At<unsigned>(self, 0) & 0xfffffffcu) == 0 ? 1 : 0;
}

// 0x00737590. `[edx+ecx+0x17CC]` is base plus index either way round: the
// byte at +0x17CC of the object, indexed by the first argument.
void NFS_THISCALL CarRenderInfo_SetWheelWobble(void* self, unsigned index, int value) {
    At<unsigned char>(self, 0x17ccu + index) =
        static_cast<unsigned char>(value);
}

// ---------------------------------------------------------------- hashes --

// 0x00737990. Two registrations at start-up: a literal key into the list at
// 0x009B2AC0 and the hash of 'DEBUG_LOD_CUBE' into the one at 0x009B0BD8.
// 0x0C7395A8 is a key, not an address -- it lies past the end of the image.
// The name is EA's, from World/CarRender.cpp.
void InitStandardModels() {
    ::nfs::render::SceneModel::ScaledRecord().Initialize(0x0c7395a8u);
    ::nfs::render::SceneModel::DebugLodCube().Initialize(str::Hash(reinterpret_cast<const char*>(NFS_AT_INT(rdata_008B48F4))));
}

// --------------------------------------------------------------- scalars --

// 0x00738120. `ret 0x4` and not one stack slot read: the argument is taken
// and dropped. `test ah,0x44` after `fnstsw` carries its meaning in the
// parity of C3 and C2, not in the bits: equal sets C3 alone, odd parity, and
// only that falls through to the global. Less, greater and unordered all
// jump, and all hand back the constant.
float NFS_STDCALL SelectSample_738120(int) {
    const float sample = NFS_OBJ(bss_009B0968);
    const float constant = NFS_OBJ(sharedFloatZero);
    if (sample == constant) {
        return sample;
    }
    return constant;
}

// 0x00738300. Advance the counter at 0x009B3714 by one, keep it modulo the
// divisor at 0x0090353C -- the quotient is dropped -- and answer with the
// sine of the argument pair folded through three constants.
long double coplightflicker(float base, int scale) {
    const int counter = Global<int>(NFS_AT(copLightFlickerCounter)) + 1;
    const int remainder = counter % ::nfs::car::CopLightFlickerPeriod();
    const float value =
        (static_cast<float>(scale) * ::nfs::car::CopLightFlickerScale() + base) *
            ::nfs::car::CopLightFlickerMultiplier() +
        NFS_OBJ(sharedHalfPi);
    Global<int>(NFS_AT(copLightFlickerCounter)) = remainder;
    return math::SineOfRadians(value);
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using CopyMatrix4x4_444fe0Fn = decltype(::nfs::math::CopyMatrix4x4_444fe0);

// 0x00738440. Dot the three globals at 0x009B098C, 0x00903550 and 0x009B0990
// -- transformed by the caller's matrix with (0,0,0,1) forced into its last
// row -- against the triple at +0x50 of the body at +0x40 of the actor. The
// transform runs in place: 0x006BD940 is handed the same buffer as its
// destination and its source, which is why the vector below is passed twice.
//
// The fourth component of the vector is left as it is found, exactly as the
// original leaves that slot of its frame untouched. The summation order is
// the original's: the first term is added to the sum of the other two.
float DotTransformed_738440(const void* matrix, void* actor) {
    if (Global<unsigned>(NFS_AT(data_00903554)) == 0) {
        return NFS_OBJ(sharedUnitAndBaseInterface, .unity);
    }
    void* const body = At<void*>(actor, 0x40);
    const float first = At<float>(body, 0x50);
    const float second = At<float>(body, 0x54);
    const float third = At<float>(body, 0x58);

    alignas(16) unsigned basis[16];
    ::nfs::Named<CopyMatrix4x4_444fe0Fn>(&::nfs::math::CopyMatrix4x4_444fe0)(basis, matrix);
    basis[12] = 0;
    basis[13] = 0;
    basis[14] = 0;
    basis[15] = 0x3f800000u;

    alignas(16) float vector[4];
    vector[0] = Global<float>(NFS_AT(bss_009B098C));
    vector[1] = Global<float>(NFS_AT(data_00903550));
    vector[2] = Global<float>(NFS_AT(bss_009B0990));
    ::nfs::Named<::nfs::math::eMulVector3Fn>(&::nfs::math::eMulVector3)(vector, basis, vector);

    return vector[0] * first + (vector[1] * second + vector[2] * third);
}

// ------------------------------------------------------------------ hull --

// 0x00738760. Andrew's monotone chain over an array of pointers: the sweep
// at 0x007385E0 once with the comparator at 0x00738560, the first point
// duplicated past the end, then the sweep again from where the first stopped
// with the comparator at 0x007385C0. The answer is the two counts added.
int BuildHull_738760(void** points, int count) {
    const int lower = math::SweepConvexHull2D(
        points, count, CodeAddress<math::HullPointComparison*>(0x00738560));
    points[count] = points[0];
    const int upper = math::SweepConvexHull2D(
        points + lower, count - lower + 1,
        CodeAddress<math::HullPointComparison*>(0x007385c0));
    return upper + lower;
}

// 0x007387A0. Interpolate the first two components towards the second point
// by the constant at 0x00903658 and copy the third across untouched. Both
// results and the third component are read before the first store, so the
// destination may be either source -- 0x00738440's neighbourhood does that.
float* InterpolateXY_7387a0(float* result, const float* from,
                            const float* to) {
    const float weight = NFS_OBJ(data_00903658);
    const float x = (from[0] - to[0]) * weight + to[0];
    const float y = (from[1] - to[1]) * weight + to[1];
    const float z = from[2];
    result[0] = x;
    result[1] = y;
    result[2] = z;
    return result;
}

// ------------------------------------------------------------ small tests --

// 0x00738840. The ring at 0x009B27EC is empty when its head points at
// itself.
int RingHasNodes_738840() {
    return NFS_OBJ(frontendRenderingCarRing, .next) != reinterpret_cast<void*>(NFS_AT_INT(frontendRenderingCarRing)) ? 1
                                                                           : 0;
}

// 0x00738920. Clear the pair at +0x50. The answer is the argument, which is
// what the original leaves in eax.
void* HandleEmitterGroupDelete(void* target) {
    At<unsigned>(target, 0x50) = 0;
    At<unsigned>(target, 0x54) = 0;
    return target;
}

// 0x00738940. Ready only when the flag at +0x60 is clear and the state at
// +0x28 has reached three.


// 0x00738960. 0x00737CC0's reader with the object one indirection away and
// a negative column rejected up front.


// 0x007389A0. Set the column, through the grid at +0x44.


// 0x007389C0. Clear it. The original leaves eax alone when there is no grid,
// so nothing can be reading that arm's answer; zero stands in for it.


// 0x007389E0.


// 0x007389F0. Finish: from state two or beyond, move to three and drop the
// flag at +0x60. The argument is taken and dropped.


// 0x00738B30. `shl` takes its count modulo thirty-two on this machine; the
// mask makes that explicit instead of leaving it to undefined behaviour.
unsigned BitOfIndex_738b30(unsigned index) {
    return 1u << ((index - 1u) & 31u);
}

// 0x00738B40. Copy the basis at +0x34 into the caller's matrix, transform
// the four floats at +0x50 by that same basis and subtract the answer from
// the matrix's last row. Vector and answer both sit on sixteen-byte
// boundaries in the original's realigned frame.


// 0x00739070. Three cases out of a chain of subtractions: zero raises bit
// one of the word at +0x3F8, three writes 1.0 to +0x3D8, four writes -1.0,
// and everything else falls through untouched. The two floats are written as
// their bit patterns, which is what the original stores.


// 0x00739230. A guarded tail jump into 0x00503C50, which is ours: calling it
// by name is the only way to reach our body, since our own jump stands at
// its first byte.
void ClearHeld_739230(void* owner) {
    void* const held = At<void*>(owner, 0x50);
    if (held != nullptr) {
        reinterpret_cast<::nfs::render::EmitterGroup*>(held)->DisableEmission();
    }
}

// 0x007395A0. Keep a name and its hash together, or clear both.
void NFS_THISCALL SetName_7395a0(void* self, const char* text) {
    if (text != nullptr) {
        const unsigned hash = str::Hash(text);
        At<const char*>(self, 0xe4) = text;
        At<unsigned>(self, 0xe0) = hash;
    } else {
        At<const char*>(self, 0xe4) = nullptr;
        At<unsigned>(self, 0xe0) = 0;
    }
}

// 0x00739990. Two answers behind one entry. In mode one the global at
// 0x0056BB20 decides between two and one; otherwise the argument is folded
// modulo the signed byte at +0x59 and used to index the signed bytes at
// +0xBC. C's remainder truncates towards zero, which is what `idiv` does, so
// a negative argument indexes below +0xBC exactly as the original does.
int NFS_THISCALL Pick_739990(void* self, int value) {
    if (At<int>(self, 0x94) == 1) {
        return ::nfs::text::GameLanguage::Current() != 0 ? 2 : 1;
    }
    const int divisor = At<signed char>(self, 0x59);
    const int remainder = value % divisor;
    return *(reinterpret_cast<const signed char*>(self) + 0xbc + remainder);
}

// 0x00739E10. The length of the ring at 0x009B2BF4: 0x0045D3A0 counts up to
// a null node, which is the whole ring.
unsigned GetNumPresetCars() {
    return stl::RingPositionOf(reinterpret_cast<void*>(NFS_AT_INT(frontendPresetCarRing)), nullptr);
}

void* GetPresetCarAt(unsigned index) {
    return stl::RingNodeAt_45d380(reinterpret_cast<void*>(NFS_AT(frontendPresetCarRing)), index);
}

// 0x00739ED0. Release both runs of surfaces the object holds: the first
// starting at +0x00 with its count at +0x2B8, the second at +0x15C with its
// count at +0x2BC. Both counts are re-read every pass, so the condition
// stays in the loop.
void PrintUsedCarTextureInfo(void* self) {
    for (int index = 0; index < At<int>(self, 0x2b8); ++index) {
        ::nfs::CodeAt<SurfaceFn>(0x00503400u)(
            At<void*>(self, static_cast<unsigned>(index) * 4u), 0u, 0u);
    }
    for (int index = 0; index < At<int>(self, 0x2bc); ++index) {
        ::nfs::CodeAt<SurfaceFn>(0x00503400u)(
            At<void*>(self, 0x15cu + static_cast<unsigned>(index) * 4u), 0u,
            0u);
    }
}


}  // namespace nfs::car

NFS_BIND_CODE(0x007374f0, nfs::car::SetFlagFromValue_7374f0);
NFS_DIAGNOSTIC_CODE(0x007374f0, nfs::car::SetFlagFromValue_7374f0);
NFS_BIND_CODE(0x00737520, nfs::car::SetPointerKeepBit_737520);
NFS_DIAGNOSTIC_CODE(0x00737520, nfs::car::SetPointerKeepBit_737520);
NFS_BIND_CODE(0x00737530, nfs::car::IsPointerClear_737530);
NFS_DIAGNOSTIC_CODE(0x00737530, nfs::car::IsPointerClear_737530);
NFS_BIND_CODE(0x00737590, nfs::car::CarRenderInfo_SetWheelWobble);
NFS_DIAGNOSTIC_CODE(0x00737590, nfs::car::CarRenderInfo_SetWheelWobble);
NFS_BIND_CODE(0x00737990, nfs::car::InitStandardModels);
NFS_DIAGNOSTIC_CODE(0x00737990, nfs::car::InitStandardModels);
NFS_BIND_CODE(0x00738120, nfs::car::SelectSample_738120);
NFS_DIAGNOSTIC_CODE(0x00738120, nfs::car::SelectSample_738120);
NFS_BIND_CODE(0x00738300, nfs::car::coplightflicker);
NFS_DIAGNOSTIC_CODE(0x00738300, nfs::car::coplightflicker);
NFS_BIND_CODE(0x00738440, nfs::car::DotTransformed_738440);
NFS_DIAGNOSTIC_CODE(0x00738440, nfs::car::DotTransformed_738440);
NFS_BIND_CODE(0x00738760, nfs::car::BuildHull_738760);
NFS_DIAGNOSTIC_CODE(0x00738760, nfs::car::BuildHull_738760);
NFS_BIND_CODE(0x007387a0, nfs::car::InterpolateXY_7387a0);
NFS_DIAGNOSTIC_CODE(0x007387a0, nfs::car::InterpolateXY_7387a0);
NFS_BIND_CODE(0x00738840, nfs::car::RingHasNodes_738840);
NFS_DIAGNOSTIC_CODE(0x00738840, nfs::car::RingHasNodes_738840);
NFS_BIND_CODE(0x00738920, nfs::car::HandleEmitterGroupDelete);
NFS_DIAGNOSTIC_CODE(0x00738920, nfs::car::HandleEmitterGroupDelete);
NFS_BIND_CODE(0x00738b30, nfs::car::BitOfIndex_738b30);
NFS_DIAGNOSTIC_CODE(0x00738b30, nfs::car::BitOfIndex_738b30);
NFS_BIND_CODE(0x00739230, nfs::car::ClearHeld_739230);
NFS_DIAGNOSTIC_CODE(0x00739230, nfs::car::ClearHeld_739230);
NFS_BIND_CODE(0x007395a0, nfs::car::SetName_7395a0);
NFS_DIAGNOSTIC_CODE(0x007395a0, nfs::car::SetName_7395a0);
NFS_BIND_CODE(0x00739990, nfs::car::Pick_739990);
NFS_DIAGNOSTIC_CODE(0x00739990, nfs::car::Pick_739990);
NFS_BIND_CODE(0x00739e10, nfs::car::GetNumPresetCars);
NFS_DIAGNOSTIC_CODE(0x00739e10, nfs::car::GetNumPresetCars);
NFS_BIND_CODE(0x00739ed0, nfs::car::PrintUsedCarTextureInfo);
NFS_DIAGNOSTIC_CODE(0x00739ed0, nfs::car::PrintUsedCarTextureInfo);

// 0x007394E0, which opens an SEH frame around its call to 0x006E9E40, is
// replaced in world/helirenderconn.cpp.

// Copies `make twins` found: byte for byte the same body at another address,
// with every relative operand still landing inside it. MSVC 7.1 instantiated
// each of these once per translation unit and the linker folded none of them.
