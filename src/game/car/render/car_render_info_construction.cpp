#include "core/original_data/shared/shared_text_separators.h"
#include "game/runtime/flow/manager.h"
#include "game/anim/channels/door_fade_storage.h"
#include "game/array/element_lifetime.h"
#include "game/car/damage/vehiclepartdamagebehaviour.h"
#include "game/file/archives/chunk_registration.h"
#include "game/memory/runtime_memory.h"
#include "game/render/resources/render_resource_lists.h"
#include "game/car/render/car_render_light_flares.h"
#include "game/car/render/car_render_texture_bindings.h"
#include "game/car/parts/car_part_culler.h"
#include "game/world/vehicles/car_texture_usage.h"
#include "game/world/legacy/wworldpos.h"
#include "game/car/parts/carpart.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/car/render/car_render_info_construction.h"
#include "game/car/render/door_transform_banks.h"
#include "platform/runtime_cleanup.h"
#include <bit>
#include <cstdint>
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

#include "game/attrib/instances/attrib.h"

namespace nfs::attrib {
Collection* FindCollectionOrDefault(unsigned class_key, unsigned collection_key);;
using FindCollectionOrDefaultFn = Collection*(unsigned class_key, unsigned collection_key);;
}  // namespace nfs::attrib

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashStringLower(const char* text);
}  // namespace nfs
namespace nfs::attrib {
void NFS_THISCALL CarRenderInfo_UpdateWheelYRenderOffset(void* self);
}  // namespace nfs::attrib
namespace nfs::math {
long double RandomScaled(float scale);
void CopyMatrix4x4_444fe0(void* destination, const void* source);
void CrossIntoFirst(float* result, const float* left, const float* right);
void NormaliseThree(float* result, const float* source);
}  // namespace nfs::math
namespace nfs::render {
void* Find_502820(unsigned key);
void* GetTextureInfo_503400(unsigned key, int warn, int unloaded);
}  // namespace nfs::render
namespace nfs::shape21 {
bool StateIsOneOfSix();
}  // namespace nfs::shape21
namespace nfs::str {
unsigned Hash(const char* text);
unsigned HashSeeded(const char* text, unsigned seed);
}  // namespace nfs::str
namespace nfs::sweep07 {
int FilterAndForward(void** array, int count);
}  // namespace nfs::sweep07
namespace nfs::world {
int NFS_THISCALL Rebuild_755800(void* self);
void NFS_THISCALL CarRenderInfo_UpdateDecalTextures(void* self, void* source);
}  // namespace nfs::world



namespace nfs::world { void NFS_THISCALL EmptyRing_74c6f0(void*); }

namespace nfs::car {
namespace {
template <class T>
volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<std::uintptr_t>(base) + offset);
}

template <class T>
volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

inline unsigned char* Bytes(void* base, unsigned offset) {
    return reinterpret_cast<unsigned char*>(reinterpret_cast<std::uintptr_t>(base) + offset);
}

inline void* Masked(unsigned word) {
    return reinterpret_cast<void*>(word & 0xfffffffcu);
}

// A float the original moves with `fld`/`fstp` rather than `mov`: the value
// goes through the register stack so that it lands the way the coprocessor
// leaves it.
inline void CopyThroughFpu(void* destination, unsigned offset,
                           const volatile float* source) {
    long double value = *source;
    __asm__("" : "+t"(value));
    *reinterpret_cast<volatile float*>(Bytes(destination, offset)) = static_cast<float>(value);
}

// Three words {0, 0, -1} per slot, `count` slots of 0xC bytes from `offset`.
inline void ClearSlots(void* self, unsigned offset, unsigned count) {
    unsigned char* slot = Bytes(self, offset);
    do {
        At<unsigned>(slot, 0x0) = 0u;
        At<unsigned>(slot, 0x4) = 0u;
        At<unsigned>(slot, 0x8) = 0xffffffffu;
        slot += 0xc;
    } while (--count != 0u);
}

// A hash with its slot index behind it: a new hash drops the index to -1.
inline void SetKey(void* self, unsigned offset, unsigned key) {
    if (key != At<unsigned>(self, offset)) {
        At<unsigned>(self, offset) = key;
        At<unsigned>(self, offset + 0x4) = 0xffffffffu;
    }
}

// The four identity matrices at 0x009B2AF0 and at 0x009B2800, written as
// the original writes them, integer words, one of each pair of rows at a
// time.
inline void ResetMatrices(float* open, float* closed) {
    using Word = unsigned __attribute__((may_alias));
    auto* const first = reinterpret_cast<Word*>(open);
    auto* const second = reinterpret_cast<Word*>(closed);
    for (unsigned word = 0u; word < DoorTransformBank::DoorCount * DoorTransformBank::MatrixWords;
         word += DoorTransformBank::MatrixWords) {
        for (unsigned cell = 0u; cell < DoorTransformBank::MatrixWords; ++cell) {
            first[word + cell] = cell % 5u == 0u ? 0x3f800000u : 0u;
        }
        for (unsigned cell = 0u; cell < DoorTransformBank::MatrixWords; ++cell) {
            second[word + cell] = cell % 5u == 0u ? 0x3f800000u : 0u;
        }
    }
}

// 0x00449320 (world/reset14.cpp): thiscall, one word, `ret 0x4`.
using PositionFn = ::nfs::world::Construct_449320Fn;
// Array callbacks return no observed value.
using ElementFn = void NFS_THISCALL(void* element);
// 0x00470730 (attrib/bind.cpp): thiscall, three words, `ret 0xC`.
using BindFn = void* NFS_THISCALL(void* self, unsigned key, unsigned zero,
                                  void* none);
// 0x004549B0, 0x00456050: cdecl.
using LowerKeyFn = unsigned(const char* text);
// 0x0045DA70 (math/random.cpp): cdecl, the answer on the register stack.
using RandomFn = long double(float scale);
// 0x00460BF0, 0x00460C20 (string/string.cpp): cdecl.
using HashFn = unsigned(const char* text);
using HashSeededFn = unsigned(const char* text, unsigned seed);
// 0x0064A020: cdecl, the answer in al (the original tests al only).
using RegionFn = bool();
// 0x00503400: cdecl, three words, the texture or null.
using GetTextureFn = void*(unsigned key, int warn, int unloaded);
// Existing texture replacement and wheel-offset entries: thiscall, no words.
using SelfFn = void NFS_THISCALL(void* self);
// 0x0074DA80: thiscall, one word, `ret 0x4`.
using DecalsFn = void NFS_THISCALL(void* self, void* source);
// 0x00755800 (world/world00755800.cpp): thiscall, no words; the answer is
// not read.
using RebuildFn = int NFS_THISCALL(void* self);
// 0x004FB7A0 (render/fieldplus.cpp): thiscall, no words.
using PivotFn = void* NFS_THISCALL(void* self);
// 0x00737000 (CarPartCuller::InitializePartEntry): thiscall, two words, `ret 0x8`.
using InitPartFn = void NFS_THISCALL(void* self, unsigned index,
                                     const float* source);
// 0x0045F7C0, 0x0045F490 (math): cdecl.
using CrossFn = void(float* result, const float* left, const float* right);
using NormaliseFn = void(float* result, const float* source);
// 0x004FB840 (render/filterandforward.cpp): cdecl, two words.
using FilterFn = int(void** array, int count);
// 0x0074D130 (world/findtaggedfieldvalue.cpp): thiscall, no words.
using TaggedFn = int NFS_THISCALL(void* self);
// 0x00502820 (render/gather.cpp): cdecl, one word.
using MaterialFn = void*(unsigned key);
// 0x00444FE0 (math/copymatrix4x4.cpp): cdecl, two words.
using CopyMatrixFn = void(void* destination, const void* source);


template<class T> T* Held(T* pointer) {
    asm volatile("" : "+r"(pointer) : : "memory");
    return pointer;
}
} // namespace

struct CarRenderInfoBuild {
    CarRenderInfoConstruction* owner;
    void* volatile* incomingRide;
    volatile int credit;
    void* volatile damageAllocation;
    float corner[4][4];
    float reach[4];
    bool traffic;
    void* Ride() const { return *incomingRide; }
};

volatile unsigned& CarRenderInfoConstruction::TextureWord(unsigned offset) {
    return *reinterpret_cast<volatile RenderInfoWord*>(
        reinterpret_cast<unsigned char*>(&textureUsage) + offset);
}

void CarRenderInfoConstruction::InitializeMembers(CarRenderInfoBuild& build) {
    auto* const self = this;
    // 0x0075F5F1..0x0075F706: members.
    ::nfs::StoreWord(self, 0x40, 0u);
    At<unsigned>(self, 0x44) = 0u;
    ::nfs::Named<PositionFn>(&::nfs::world::Construct_449320)(
        Bytes(self, 0x48), 0x3ccccccdu);
    effects.next = &effects;
    effects.previous = &effects;
    build.credit = 0;
    unk_158 = 0u;
    ::nfs::array::ConstructElements(
        Bytes(self, 0x15c), 0x8u, 0x1c,
        CodeAddress<ElementFn*>(0x0073eec0u),
        CodeAddress<ElementFn*>(0x0074c6f0u));
    build.credit = 1;
    ClearSlots(self, 0x23c, 0x49u);
    ClearSlots(self, 0x5a8, 0x49u);
    ClearSlots(self, 0x914, 0x30u);
    ClearSlots(self, 0xb54, 0x2u);
    ClearSlots(self, 0xb6c, 0x2u);
    ::nfs::array::ConstructElements(
        const_cast<RenderInfoWord*>(modelSlots), 0x4u, 0x17c,
        &ConstructPartModelSlot, &DestroyPartModelSlot);

}

void CarRenderInfoConstruction::BindRideAttributes(CarRenderInfoBuild& build) {
    auto* const self = this;
    // 0x0075F70B..0x0075F7B1: the ecar handle bound for the ride type.
    wantedLights = 0u;
    heldLights = 0u;
    ::nfs::FillWords(Bytes(self, 0x1640), 0u, 0x58u);
    unk_17a0 = 0u;
    sphereRadiusBits = 0x40400000u;
    build.credit = 2;
    ::nfs::CodeAt<BindFn>(0x00470730u)(Bytes(self, 0x17ac), 0xeec2271au, 0u,
                                       nullptr);
    auto* const selectedRide = Held(build.Ride());
    unk_17c0 = 0u;
    unk_17c4 = 0u;
    unk_17c8 = 0u;
    unk_17cc = 0u;
    unk_17cd = 0u;
    unk_17ce = 0u;
    unk_17cf = 0u;
    {
        const char* const name = reinterpret_cast<const char*>(
            Bytes(Global<void*>(NFS_AT(bss_009B09D8)),
                  At<unsigned>(selectedRide, 0x0) * 0xd0u + 0x10u));
        build.credit = 3;
        const unsigned key = ::nfs::Named<LowerKeyFn>(&::nfs::HashStringLower)(name);
        void* const collection =
            ::nfs::Named<::nfs::attrib::FindCollectionOrDefaultFn>(&::nfs::attrib::FindCollectionOrDefault)(0xa5b543b7u, key);
        attributes.SetCollection(static_cast<attrib::Collection*>(collection));
    }

}

void CarRenderInfoConstruction::SnapshotGeometry(CarRenderInfoBuild& build) {
    auto* const self = this;
    // 0x0075F7B6..0x0075F82C: the corners out of the ecar record.
    unsigned char* const layout = At<unsigned char*>(self, 0x17b4);
    signedLayout =
        static_cast<signed char>(At<unsigned char>(layout, 0x11c)) < 0 ? 1u
                                                                        : 0u;
    unk_00 = 0u;
    for (unsigned i = 0u; i < 4u; ++i) {
        const unsigned char* const record = layout + 0x10 + i * 0x10u;
        auto* const position = reinterpret_cast<volatile RenderInfoWord*>(build.corner[i]);
        position[0] = *reinterpret_cast<const volatile RenderInfoWord*>(record);
        position[1] = *reinterpret_cast<const volatile RenderInfoWord*>(record + 4);
        position[2] = *reinterpret_cast<const volatile RenderInfoWord*>(record + 8);
        *reinterpret_cast<volatile RenderInfoWord*>(&build.reach[i]) =
            *reinterpret_cast<const volatile RenderInfoWord*>(record + 12);
    }

    // 0x0075F82E..0x0075F8E7.
    unk_120 = NFS_OBJ(data_00903318);
    unk_124 = NFS_OBJ(data_00903318);
    unk_128 = NFS_OBJ(data_0090331C);
    unk_12c = NFS_OBJ(data_0090331C);
    for (unsigned i = 0u; i < 4u; ++i) {
        At<unsigned>(self, 0x130 + i * 4u) = 0x3f800000u;
        At<unsigned>(self, 0x140 + i * 4u) = 0x3f800000u;
    }
    void* const selectedRide = Held(build.Ride());
    unk_10[0] = 0u;
    unk_10[1] = 0u;
    unk_10[2] = 0u;
    unk_20[0] = 0u;
    unk_20[1] = 0u;
    unk_20[2] = 0u;
    unk_30[0] = 0u;
    unk_30[1] = 0u;
    unk_30[2] = 0u;
    unsigned lastColumn;
    if (Global<int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) == 3) {
        firstModelColumn = std::bit_cast<int>(At<unsigned>(selectedRide, 0x10));
        lastColumn = At<unsigned>(selectedRide, 0x14);
    } else {
        firstModelColumn = std::bit_cast<int>(At<unsigned>(selectedRide, 0x8));
        lastColumn = At<unsigned>(selectedRide, 0xc);
    }
    void* const currentRide = Held(build.Ride());
    lastModelColumn = std::bit_cast<int>(lastColumn);
    unk_1630 = At<unsigned>(currentRide, 0x38);
    unk_8c = 0xffffu;
    ride = currentRide;
    phase =
        static_cast<float>(::nfs::Named<RandomFn>(&::nfs::math::RandomScaled)(1.0f));

}

void CarRenderInfoConstruction::BindTextureTables(CarRenderInfoBuild& build) {
    auto* const self = this;
    const auto hash = ::nfs::Named<HashFn>(&::nfs::str::Hash);
    const char* const front = reinterpret_cast<const char*>(NFS_AT(frontWindowPartName));
    const char* const defroster = reinterpret_cast<const char*>(NFS_AT(rearDefrosterPartName));
    // 0x0075F8ED..0x0075F9E9: the texture info for the ride.
    At<unsigned>(self, 0x17a4) = 0u;
    unsigned char* const type =
        Bytes(Global<void*>(NFS_AT(bss_009B09D8)),
              At<unsigned>(At<void*>(self, 0x84), 0x0) * 0xd0u);
    build.traffic = At<int>(type, 0x94) == 2;
    ::nfs::FillWords(Bytes(self, 0xb84), 0u, 0x17cu);
    carType = type;
    unk_f8 = 0u;
    ::nfs::world::CarTextureUsage::BuildForRide(
        reinterpret_cast<::nfs::world::CarTextureUsageRecord*>(Bytes(self, 0x12a0)),
        At<void*>(self, 0x84), 0);
    primary[0].unk_0 = TextureWord(0x2c0);
    primary[1].unk_0 = TextureWord(0x2c4);
    primary[2].unk_0 = TextureWord(0x2c8);
    primary[5].unk_0 = TextureWord(0x2d4);
    primary[6].unk_0 = TextureWord(0x2cc);
    primary[7].unk_0 = TextureWord(0x2d0);
    primary[8].unk_0 = TextureWord(0x2d8);
    primary[9].unk_0 = TextureWord(0x2dc);
    primary[10].unk_0 = TextureWord(0x2e0);
    primary[12].unk_0 = TextureWord(0x310);
    primary[3].unk_0 = 0xa7366ae6u;
    primary[4].unk_0 = 0x3c84d757u;
    primary[11].unk_0 = 0x5799e60bu;


    if (build.traffic) {
        // "TRAFFIC_TIRE"
        SetKey(self, 0x2d0,
               hash(reinterpret_cast<const char*>(NFS_AT(rdata_008B5344))));
    }

    // 0x0075FA16..0x0075FAF0: the window keys, twice.

    const char* const rear = reinterpret_cast<const char*>(NFS_AT(rdata_008B5338));
    const char* const leftFront = reinterpret_cast<const char*>(NFS_AT(rdata_008B5324));
    const char* const leftRear = reinterpret_cast<const char*>(NFS_AT(rdata_008B5310));
    const char* const rightFront = reinterpret_cast<const char*>(NFS_AT(rdata_008B52FC));
    const char* const rightRear = reinterpret_cast<const char*>(NFS_AT(rdata_008B52E8));

    primary[13].unk_0 = hash(front);
    primary[14].unk_0 = hash(rear);
    primary[15].unk_0 = hash(leftFront);
    primary[16].unk_0 = hash(leftRear);
    primary[17].unk_0 = hash(rightFront);
    primary[18].unk_0 = hash(rightRear);
    primary[19].unk_0 = hash(defroster);
    primary[20].unk_0 = hash(front);
    primary[21].unk_0 = hash(rear);
    primary[22].unk_0 = hash(leftFront);
    primary[23].unk_0 = hash(leftRear);
    primary[24].unk_0 = hash(rightFront);
    primary[25].unk_0 = hash(rightRear);
    primary[26].unk_0 = hash(defroster);

    // 0x0075FAF6..0x0075FBE6.
    primary[37].unk_0 = TextureWord(0x2e4);
    primary[38].unk_0 = TextureWord(0x2e8);
    primary[39].unk_0 = TextureWord(0x2ec);
    primary[40].unk_0 = TextureWord(0x2f0);
    primary[41].unk_0 = TextureWord(0x2f4);
    primary[42].unk_0 = TextureWord(0x2f8);
    primary[43].unk_0 = TextureWord(0x2fc);
    primary[44].unk_0 = TextureWord(0x300);
    primary[45].unk_0 = TextureWord(0x304);
    primary[46].unk_0 = TextureWord(0x308);
    primary[27].unk_0 = 0xa7e6ea53u;
    primary[28].unk_0 = 0xa532fc46u;
    extraA[0].unk_0 = 0x17f9f794u;
    SetKey(self, 0xb58, 0x85e9c79eu);
    extraA[1].unk_0 = TextureWord(0x2c8);
    extraB[0].unk_0 = 0x17f9f794u;
    SetKey(self, 0xb70, 0x17f9f794u);
    extraB[1].unk_0 = TextureWord(0x2c8);
    ::nfs::render::SwitchCarRenderSkin(
        reinterpret_cast<::nfs::render::CarRenderTextureBindings*>(self),
        At<void*>(self, 0x84));

}

void CarRenderInfoConstruction::PrepareShadows(CarRenderInfoBuild& build) {
    auto* const self = this;
    const auto hash = ::nfs::Named<HashFn>(&::nfs::str::Hash);
    const auto getTexture = ::nfs::Named<GetTextureFn>(&::nfs::render::GetTextureInfo_503400);
    // 0x0075FBEB..0x0075FC46: the body texture, the regional variant when
    // one is loaded.

    unsigned body = TextureWord(0x2d4);
    if (::nfs::Named<RegionFn>(&::nfs::shape21::StateIsOneOfSix)()) {
        const unsigned regional = ::nfs::Named<HashSeededFn>(&::nfs::str::HashSeeded)(
            reinterpret_cast<const char*>(NFS_AT(europeanRegionSuffix)), body);
        if (getTexture(regional, 0, 0) != nullptr) {
            body = regional;
        }
    }
    {
        void* const texture = getTexture(body, 0, 0);
        if (texture != nullptr) {
            At<unsigned char>(texture, 0x54) = 0u;
        }
    }
    SetKey(self, 0x27c, body);

    // 0x0075FC46..0x0075FCDA.
    reinterpret_cast<::nfs::render::CarRenderTextureBindings*>(self)->ResetReplacementTextures();
    ::nfs::Named<DecalsFn>(&::nfs::world::CarRenderInfo_UpdateDecalTextures)(self, build.Ride());
    SetKey(self, 0x2c4, 0xa244d489u);
    ::nfs::Named<RebuildFn>(&::nfs::world::Rebuild_755800)(self);
    {
        // "CARSHADOW"
        const unsigned shadow =
            hash(reinterpret_cast<const char*>(NFS_AT(rdata_008B52DC)));
        shadowTexture = getTexture(shadow, 1, 0);
        shadowMask = getTexture(0xbadb4475u, 0, 0);
    }
    if (shadowTexture != nullptr) {
        At<unsigned char>(shadowTexture, 0x54) = 0u;
        At<unsigned char>(shadowTexture, 0x51) = 2u;
    }
    if (shadowMask != nullptr) {
        At<unsigned char>(shadowMask, 0x54) = 0u;
        At<unsigned char>(shadowMask, 0x51) = 3u;
    }

}

void CarRenderInfoConstruction::InitializePartGeometry(CarRenderInfoBuild& build) {
    auto* const self = this;
    // 0x0075FCDA..0x0075FD29: the pivot of the base model.
    {
        void* const model = Masked(
            At<unsigned>(self, 0xb84u + std::bit_cast<unsigned>(firstModelColumn) * 4u));
        if (model != nullptr) {
            const float* const pivot = static_cast<const float*>(
                ::nfs::CodeAt<PivotFn>(0x004fb7a0u)(model));
            const volatile float* const zero = &Global<const float>(NFS_AT(sharedFloatZero));
            CopyThroughFpu(self, 0xc0, pivot != nullptr ? pivot + 0 : zero);
            CopyThroughFpu(self, 0xc4, pivot != nullptr ? pivot + 1 : zero);
            CopyThroughFpu(self, 0xc8, pivot != nullptr ? pivot + 2 : zero);
        }
    }
    ::nfs::render::CreateCarRenderLightFlares(
        reinterpret_cast<::nfs::render::CarRenderLightFlares*>(self));

    // 0x0075FD36..0x0075FE9F: the culler's parts. The fifth takes the first
    // corner again (`lea ecx,[esp+0x40]` before its two pushes); the
    // eleventh takes the middle of the two midpoints.
    {
        void* const culler = Bytes(self, 0x1640);
        const auto initPart = ::nfs::Named<InitPartFn>(&::nfs::car::CarPartCuller::InitializePartEntry);
        initPart(culler, 0u, build.corner[0]);
        initPart(culler, 1u, build.corner[1]);
        initPart(culler, 2u, build.corner[2]);
        initPart(culler, 3u, build.corner[3]);

        // 0x0075FD73..0x0075FE01: each sum stays wide for x and y; the z
        // sum is rounded (`fstp`) before its halving.
        float middle[3];
        float across[3];
        {
            const long double x = static_cast<long double>(build.corner[3][0]) +
                                  build.corner[0][0];
            const long double y = static_cast<long double>(build.corner[3][1]) +
                                  build.corner[0][1];
            volatile float z = static_cast<long double>(build.corner[3][2]) +
                               build.corner[0][2];
            middle[0] = static_cast<float>(x * 0.5f);
            middle[1] = static_cast<float>(y * 0.5f);
            middle[2] = static_cast<float>(z * 0.5f);
        }
        {
            const long double x = static_cast<long double>(build.corner[2][0]) +
                                  build.corner[1][0];
            const long double y = static_cast<long double>(build.corner[2][1]) +
                                  build.corner[1][1];
            volatile float z = static_cast<long double>(build.corner[1][2]) +
                               build.corner[2][2];
            across[0] = static_cast<float>(x * 0.5f);
            across[1] = static_cast<float>(y * 0.5f);
            across[2] = static_cast<float>(z * 0.5f);
        }
        initPart(culler, 4u, build.corner[0]);
        initPart(culler, 5u, build.corner[1]);
        initPart(culler, 6u, build.corner[2]);
        initPart(culler, 7u, build.corner[3]);
        initPart(culler, 8u, build.corner[0]);
        initPart(culler, 9u, build.corner[2]);
        {
            const long double x = static_cast<long double>(across[0]) +
                                  middle[0];
            const long double y = static_cast<long double>(across[1]) +
                                  middle[1];
            volatile float z = static_cast<long double>(across[2]) +
                               middle[2];
            middle[0] = static_cast<float>(x * 0.5f);
            middle[1] = static_cast<float>(y * 0.5f);
            middle[2] = static_cast<float>(z * 0.5f);
        }
        initPart(culler, 10u, middle);
    }

}

void CarRenderInfoConstruction::FilterModelLevels(CarRenderInfoBuild& build) {
    auto* const self = this;
    // 0x0075FEA4..0x0075FFE4: the normal of the first three corners,
    // scaled by the largest fourth word. Nothing reads it after this.
    {
        float left[3];
        float right[3];
        float normal[3];
        {
            const long double x =
                static_cast<long double>(build.corner[0][0]) - build.corner[1][0];
            const long double y =
                static_cast<long double>(build.corner[0][1]) - build.corner[1][1];
            left[2] = static_cast<float>(
                static_cast<long double>(build.corner[0][2]) - build.corner[1][2]);
            left[0] = static_cast<float>(x);
            left[1] = static_cast<float>(y);
        }
        {
            const long double x =
                static_cast<long double>(build.corner[1][0]) - build.corner[2][0];
            const long double y =
                static_cast<long double>(build.corner[1][1]) - build.corner[2][1];
            right[2] = static_cast<float>(
                static_cast<long double>(build.corner[1][2]) - build.corner[2][2]);
            right[0] = static_cast<float>(x);
            right[1] = static_cast<float>(y);
        }
        ::nfs::Named<CrossFn>(&::nfs::math::CrossIntoFirst)(normal, left, right);
        ::nfs::Named<NormaliseFn>(&::nfs::math::NormaliseThree)(normal, normal);
        // `test ah,0x5; jp` keeps the running value unless it is below the
        // next (unordered keeps it).
        float largest = build.reach[0];
        for (unsigned i = 1u; i < 4u; ++i) {
            if (largest < build.reach[i]) {
                largest = build.reach[i];
            }
        }
        volatile float* const scaled = normal;
        scaled[0] = normal[0] * largest;
        scaled[1] = normal[1] * largest;
        scaled[2] = normal[2] * largest;
    }

    // 0x0075FFA8..0x007600D6: for every level from +0x1628 to +0x162C the
    // 0x4C part slots are gathered and handed to 0x004FB840. The slots of
    // the table at 0x00760568 that read 0 (parts 0, 23, 33, 42, 44, 62..65)
    // keep their model on the base level, and above it only when it differs
    // (word +0x8) from the level below; every other slot is left empty.
    for (unsigned levelBits = std::bit_cast<unsigned>(firstModelColumn);
         std::bit_cast<int>(levelBits) <
             std::bit_cast<int>(std::bit_cast<unsigned>(lastModelColumn) + 1u);
         ++levelBits) {
        const int level = std::bit_cast<int>(levelBits);
        void* list[0x4c];
        ::nfs::FillWords(list, 0u, 0x4cu);
        for (int part = 0; part < 0x4c; ++part) {
            unsigned char* const entry =
                Bytes(self, 0xb80u + levelBits * 4u + static_cast<unsigned>(part) * 0x14u);
            void* const model = Masked(At<unsigned>(entry, 0x4));
            void* below = nullptr;
            if (level > At<int>(self, 0x1628)) {
                below = Masked(At<unsigned>(entry, 0x0));
            }
            if (model == nullptr) {
                list[part] = nullptr;
                continue;
            }
            switch (part) {
            case 0:
            case 23:
            case 33:
            case 42:
            case 44:
            case 62:
            case 63:
            case 64:
            case 65: {
                const int base = At<int>(self, 0x1628);
                if (level == base || below == nullptr) {
                    list[part] = model;
                } else if (level > base &&
                           At<unsigned>(below, 0x8) !=
                               At<unsigned>(model, 0x8)) {
                    list[part] = model;
                }
                break;
            }
            default:
                list[part] = nullptr;
                break;
            }
        }
        ::nfs::Named<FilterFn>(&::nfs::sweep07::FilterAndForward)(list, 0x4c);
    }

}

void CarRenderInfoConstruction::ResolveMaterials(CarRenderInfoBuild& build) {
    auto* const self = this;
    const auto hash = ::nfs::Named<HashFn>(&::nfs::str::Hash);
    void* const selectedRide = Held(build.Ride());
    // 0x007600DC..0x00760187: light materials.
    {
        const auto material = ::nfs::Named<MaterialFn>(&::nfs::render::Find_502820);
        const auto tagged = ::nfs::CodeAt<TaggedFn>(0x0074d130u);
        void* const paint = At<void*>(selectedRide, 0x178);
        paintMaterial = material(
            static_cast<unsigned>(paint != nullptr ? tagged(paint) : 0));
        // "CARBONFIBER"
        carbonMaterial =
            material(hash(reinterpret_cast<const char*>(NFS_AT(rdata_008B52D0))));
        void* const rims = At<void*>(selectedRide, 0x254);
        rimMaterial = material(static_cast<unsigned>(
            rims != nullptr ? tagged(rims) : 0x471a1dca));
        void* const decal = At<void*>(selectedRide, 0x180);
        void* const part = At<void*>(selectedRide, 0x150);
        void* found = nullptr;
        if (part != nullptr &&
            (static_cast<::nfs::car::CarPart*>(part)->field_5 >> 5) >= 1 && decal != nullptr) {
            const int key = tagged(decal);
            if (key != 0) {
                found = material(static_cast<unsigned>(key));
            }
        }
        decalMaterial = found;
    }
    unk_e8 = 0u;
    unk_ec = 0u;
    unk_f0 = 0u;
    ::nfs::Named<SelfFn>(&::nfs::attrib::CarRenderInfo_UpdateWheelYRenderOffset)(self);

}

void CarRenderInfoConstruction::ResolveWheelRadii(CarRenderInfoBuild& build) {
    auto* const self = this;
    const char* const front = reinterpret_cast<const char*>(NFS_AT(frontWindowPartName));
    // 0x0076018C..0x00760204: two radii out of the base level's wheels.
    {
        const int base = At<int>(self, 0x1628);
        void* const front = Masked(At<unsigned>(self, 0x10acu + std::bit_cast<unsigned>(base) * 4u));
        void* const rear = Masked(At<unsigned>(self, 0x10c0u + std::bit_cast<unsigned>(base) * 4u));
        void* first = nullptr;
        if (front != nullptr) {
            first = ::nfs::file::ChunkModelReference::FindRecord(front, 0xa4ccd4acu);
        }
        void* second = nullptr;
        if (rear != nullptr) {
            second = ::nfs::file::ChunkModelReference::FindRecord(rear, 0xb2e13a0du);
        }
        const volatile float* const zero = &Global<const float>(NFS_AT(sharedFloatZero));
        if (first != nullptr) {
            if (second == nullptr) {
                second = first;
            }
            CopyThroughFpu(self, 0x150,
                           &At<const float>(first, 0x44));
        } else {
            CopyThroughFpu(self, 0x150, zero);
        }
        CopyThroughFpu(self, 0x154,
                       second != nullptr ? &At<const float>(second, 0x44)
                                         : zero);
    }

}

void CarRenderInfoConstruction::ReloadSpecialMatrices() {
    auto* const self = this;
    // 0x0076020A..0x007603E4: ride type 0x33 reloads the global matrices.
    if (At<int>(At<void*>(self, 0x84), 0x0) == 0x33) {
        using Word = unsigned __attribute__((may_alias));
        for (float& output : ::nfs::anim::DoorFadeChannelsOutput()) {
            *reinterpret_cast<volatile Word*>(&output) = 0u;
        }
        auto& open = OpenDoorTransforms();
        auto& closed = ClosedDoorTransforms();
        ResetMatrices(::nfs::Opaque(open.values), ::nfs::Opaque(closed.values));
        void* const model = Masked(
            At<unsigned>(self, 0xd50u + std::bit_cast<unsigned>(firstModelColumn) * 4u));
        if (model != nullptr) {
            static const unsigned kFirst[4] = {0xf91bca96u, 0x8de14c29u,
                                               0x60989ecau, 0xd0f2cd17u};
            static const unsigned kSecond[4] = {0x58a2a425u, 0x8fe91dd8u,
                                                0x05c907d9u, 0x7b3cd206u};
            const auto copyMatrix = ::nfs::Named<CopyMatrixFn>(&::nfs::math::CopyMatrix4x4_444fe0);
            for (unsigned i = 0u; i < DoorTransformBank::DoorCount; ++i) {
                void* const a = ::nfs::file::ChunkModelReference::FindRecord(model, kFirst[i]);
                void* const b = ::nfs::file::ChunkModelReference::FindRecord(model, kSecond[i]);
                if (a != nullptr && b != nullptr) {
                    copyMatrix(::nfs::Opaque(open.Matrix(i)),
                               Bytes(a, 0x10));
                    copyMatrix(::nfs::Opaque(closed.Matrix(i)),
                               Bytes(b, 0x10));
                }
            }
        }
    }

}

void CarRenderInfoConstruction::CreateDamageAttachment(CarRenderInfoBuild& build) {
    auto* const self = this;
    // 0x007603E6..0x0076044C: the ride types with part damage.
    {
        const int kind = At<int>(At<void*>(self, 0x84), 0x0);
        if (kind == 0x3 || kind == 0x39 || kind == 0x3d || kind == 0x47 ||
            kind == 0x49 || kind == 0x48 || kind == 0x4b || kind == 0x4c ||
            kind == 0x4d) {
            void* const block = ::nfs::memory::runtime::Allocate(0xd0u);
            build.damageAllocation = block;
            build.credit = 4;
            void* built = nullptr;
            if (block != nullptr) {
                built = ::nfs::car::VehiclePartDamageBehaviour::ConstructEntry(
                    static_cast<::nfs::car::VehiclePartDamageBehaviour*>(block), self);
            }
            build.credit = 3;
            auxiliary = built;
        }
    }

}

void CarRenderInfoConstruction::BindWindowVariants() {
    auto* const self = this;
    const auto hash = ::nfs::Named<HashFn>(&::nfs::str::Hash);
    const char* const front = reinterpret_cast<const char*>(NFS_AT(frontWindowPartName));
    const char* const defroster = reinterpret_cast<const char*>(NFS_AT(rearDefrosterPartName));
    // 0x0076044F..0x00760547.
    SetKey(self, 0x2dc, hash(front));
    SetKey(self, 0x2e8, hash(front));
    SetKey(self, 0x2f4, hash(front));
    SetKey(self, 0x300, hash(front));
    SetKey(self, 0x30c, hash(front));
    SetKey(self, 0x318, hash(front));
    SetKey(self, 0x324, hash(defroster));
}

void CarRenderInfoConstruction::Build(void* payload) {
    auto& build = *static_cast<CarRenderInfoBuild*>(payload);
    auto* const owner = build.owner;
    owner->InitializeMembers(build);
    owner->BindRideAttributes(build);
    owner->SnapshotGeometry(build);
    owner->BindTextureTables(build);
    owner->PrepareShadows(build);
    owner->InitializePartGeometry(build);
    owner->FilterModelLevels(build);
    owner->ResolveMaterials(build);
    owner->ResolveWheelRadii(build);
    owner->ReloadSpecialMatrices();
    owner->CreateDamageAttachment(build);
    owner->BindWindowVariants();
    // RunWithRuntimeCleanup invokes cleanup on normal return as well.
    build.credit = -1;
}

void CarRenderInfoConstruction::ReleaseOne(void* payload) {
    auto& build = *static_cast<CarRenderInfoBuild*>(payload);
    const int credit = build.credit;
    build.credit = credit - 1;
    auto* const owner = build.owner;
    switch (credit) {
    case 4:
        // The accepted cdecl provider reads only the allocation word.
        ::nfs::memory::runtime::Release(build.damageAllocation);
        break;
    case 3: owner->attributes.Release(); break;
    case 2:
        ::nfs::array::DestroyElements(const_cast<RenderInfoWord*>(owner->modelSlots),
                                  4u, 380, &DestroyPartModelSlot);
        break;
    case 1:
        ::nfs::array::DestroyElements(owner->partLists, 8u, 28, &world::EmptyRing_74c6f0);
        break;
    case 0: reinterpret_cast<render::RenderEffectList*>(&owner->effects)->Clear(); break;
    }
}

void CarRenderInfoConstruction::FinishRemaining(void* payload) {
    auto& build = *static_cast<CarRenderInfoBuild*>(payload);
    if (build.credit < 0) return;
    platform::RunWithRuntimeCleanup(ReleaseOne, FinishRemaining, payload);
}

void* CarRenderInfoConstruction::Initialize(void* volatile* incomingRide) {
    CarRenderInfoBuild build;
    build.owner = Held(this);
    build.incomingRide = incomingRide;
    build.credit = -1;
    platform::RunWithRuntimeCleanup(Build, FinishRemaining, &build);
    return build.owner;
}

__attribute__((noipa,used)) static void* ConstructIncoming(
    CarRenderInfoConstruction* owner, void* volatile* incomingRide) {
    return owner->Initialize(incomingRide);
}

// Borrow original S+4 rather than a private copy of the incoming ride word.
__attribute__((naked,noipa)) void* NFS_THISCALL ConstructCarRenderInfo(
    CarRenderInfoConstruction*, void*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset %%ebp,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "andl $-16,%%esp\n\tsubl $8,%%esp\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %P[construct]\n\tmovl %%ebp,%%esp\n\tpopl %%ebp\n\t"
        ".cfi_def_cfa %%esp,4\n\t.cfi_restore %%ebp\n\tret $4"
        : : [construct] "i"(&ConstructIncoming) : "memory");
}
} // namespace nfs::car

NFS_BIND_CODE(0x0075f5d0, nfs::car::ConstructCarRenderInfo);
NFS_DIAGNOSTIC_CODE(0x0075f5d0, nfs::car::ConstructCarRenderInfo);
