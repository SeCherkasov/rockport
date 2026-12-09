#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/runtime/flow/manager.h"
#include "game/car/original_data/car_resource_slots.h"
#include "game/car/render/car_part_name_resolver.h"
#include "game/car/render/car_part_grid.h"
#include "game/file/archives/solid_section_registry.h"
#include "game/render/models/scene_model.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void ResetBounds3D_45fb70(void* least, void* greatest);;
using ResetBounds3D_45fb70Fn = void(void* least, void* greatest);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void MergeRangeWithRange(float* low, float* high, const float* otherLow, const float* otherHigh);
}  // namespace nfs::math
namespace nfs::memory {
void NFS_THISCALL Release_45f2e0(void* self, void* block);
}  // namespace nfs::memory
namespace nfs::render {


void* NFS_THISCALL Find_4fbac0(void* self, unsigned key);
}  // namespace nfs::render



// zWorld.obj: CarRenderInfo rebuilding its part models.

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

long double Wide(float value) {
    return value;
}

}  // namespace

// 0x00755800, 1556 bytes. Rebuilds the part models of a car render info.
// The box +0x90/+0xA0 is reset (0x0045FB70). Every model word of the
// 0x4C parts by five levels of detail (+0xB84, part*5 + lod, low two bits
// flags) between the lods +0x1628 and +0x162C is released when its model
// is loaded: 0x00501480, then the slot pool at [0x009B091C] (0x0045F2E0).
// Then for every part the ride info +0x84 has (+0x48 + part*4) each lod,
// narrowed into the special range the ride info may give (0x00739B40, in
// the front end when [0x00925E90] is 3), is named (0x00751540) and, if
// named, built from the slot pool (0x00465F70, 0x00506AF0); a model that
// fails to load (+0xC) is released again. A built model gets a texture
// replacement table (0x004FB6E0): parts 0x46..0x4B their own eight at
// part*0x60 - 0x112C, part 0x3F the 0x49 at +0x5A8 when the skin record the
// ride info's +0x144 names (+0xA, via [0x009B09D4]) carries key 0x721AFF7C
// with a value (+0xF8 = 1), else the 0x49 at +0x23C (+0xF8 = 0), and every
// other part the 0x49 at +0x23C. Fourteen parts then widen the box by the
// model of the lowest lod (0x00501570, 0x0045FD30). Parts 0x43 and 0x22
// borrow the model of parts 0x42 and 0x18 when they have none of their own.
// The lowest-lod models of parts 0x42 and 0x43 give the half extents
// +0x120/+0x128 and +0x124/+0x12C; the box gives the centre +0xB0..+0xB8,
// the X sum kept wide as in the original. Part 0 names the solid
// (0x00505340) whose three lookups (0x004FBAC0) go to +0x1284..+0x128C.
// Part 0x2D's flag bit is set unless the ride info's +0xF8 has any of
// bits 0xE0 in +5, and the damage state is reset (0x00737C00, whose
// answer stays in eax). Thiscall, no stack words, bare `ret`.
using Rebuild755800FreeFn = void NFS_THISCALL(void* pool, void* block);
using Rebuild755800RangeFn = bool NFS_THISCALL(void* self, unsigned part,
                                               int* low, int* high,
                                               unsigned char front_end);
using Rebuild755800MallocFn = unsigned char* NFS_THISCALL(void* pool);
using Rebuild755800MergeFn = void(float* low, float* high,
                                  const float* other_low,
                                  const float* other_high);
using Rebuild755800FindFn = void* NFS_THISCALL(void* self, unsigned key);

static unsigned& Model_755800(void* self, int part, int lod) {
    return At<unsigned>(self, 0xb84 + static_cast<unsigned>(lod + part * 5) *
                                          4);
}

// Builds the model named `name` into `slot`; answers it, or null when it
// did not load and was released again.
static unsigned char* Build_755800(unsigned& slot, unsigned name) {
    unsigned char* const model = ::nfs::CodeAt<Rebuild755800MallocFn>(0x00465f70u)(
        NFS_OBJ(partModelPool));
    slot = (slot & 1) | reinterpret_cast<unsigned>(model);
    reinterpret_cast<::nfs::render::SceneModel*>(model)->Initialize(name);
    if (At<void*>(model, 0xc) == nullptr) {
        reinterpret_cast<::nfs::render::SceneModel*>(model)->Release();
        ::nfs::Named<Rebuild755800FreeFn>(&::nfs::memory::Release_45f2e0)(NFS_OBJ(partModelPool),
                                                 model);
        slot &= 1;
        return nullptr;
    }
    return model;
}

static long double Extent_755800(float high, float low) {
    long double span = Wide(high) - low;
    if (span < NFS_OBJ(sharedFloatZero)) {
        span = -span;
    }
    return span;
}

// Parts whose lowest-lod model widens the box.
static const unsigned char kWidens_755800[0x40] = {
    1, 0, 1, 1, 0, 0, 0, 0, 0, 0, 1, 1, 1, 0, 0, 1,
    1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1,
};

int NFS_THISCALL Rebuild_755800(void* self) {
    unsigned char* const info = static_cast<unsigned char*>(self);
    ::nfs::Named<::nfs::math::ResetBounds3D_45fb70Fn>(&::nfs::math::ResetBounds3D_45fb70)(&At<float>(info, 0x90),
                                            &At<float>(info, 0xa0));
    for (int part = 0; part < 0x4c; ++part) {
        for (int lod = At<int>(info, 0x1628); lod <= At<int>(info, 0x162c);
             ++lod) {
            unsigned& slot = Model_755800(info, part, lod);
            void* const model = reinterpret_cast<void*>(slot & ~3u);
            if (model != nullptr && At<void*>(model, 0x8) != nullptr) {
                reinterpret_cast<::nfs::render::SceneModel*>(model)->Release();
                ::nfs::Named<Rebuild755800FreeFn>(&::nfs::memory::Release_45f2e0)(
                    NFS_OBJ(partModelPool), model);
                slot &= 1;
            }
        }
    }

    unsigned char* const ride = At<unsigned char*>(info, 0x84);
    for (int part = 0; part < 0x4c; ++part) {
        void* const piece = At<void*>(ride, 0x48 + part * 4);
        if (piece == nullptr) {
            continue;
        }
        for (int lod = At<int>(info, 0x1628); lod <= At<int>(info, 0x162c);
             ++lod) {
            int chosen = lod;
            int low;
            int high;
            if (::nfs::CodeAt<Rebuild755800RangeFn>(0x00739b40u)(
                    ride, part, &low, &high,
                    Global<int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) == 3)) {
                int narrowed = lod > low ? lod : low;
                if (high < narrowed) {
                    narrowed = high;
                }
                chosen = narrowed;
            }
            const unsigned name =
                ::nfs::car::CarPartNameResolver::ForPart(
                    static_cast<const ::nfs::car::CarPart*>(piece), 0, chosen);
            if (name == 0) {
                continue;
            }
            unsigned char* const model =
                Build_755800(Model_755800(info, part, lod), name);
            if (model == nullptr) {
                continue;
            }
            if (part >= 0x46 && part <= 0x4b) {
                reinterpret_cast<::nfs::render::SceneModel*>(model)->AttachReplacementTextureTable(info + part * 0x60 - 0x112c, 8);
                continue;
            }
            if (part != 0x3f) {
                reinterpret_cast<::nfs::render::SceneModel*>(model)->AttachReplacementTextureTable(info + 0x23c, 0x49);
                continue;
            }
            bool carbon = false;
            const unsigned short skin =
                At<unsigned short>(At<void*>(ride, 0x144), 0xa);
            if (skin != 0xffff) {
                unsigned char* const base = Global<unsigned char*>(NFS_AT(bss_009B09D4));
                const short* const list =
                    At<short*>(base, 0x14) + static_cast<unsigned>(skin);
                const int count = list[0];
                unsigned char* const keys = At<unsigned char*>(base, 0x1c);
                for (int k = 0; k < count; ++k) {
                    unsigned char* const entry = keys + list[1 + k] * 8;
                    if (At<unsigned>(entry, 0x0) == 0x721aff7cu) {
                        carbon = entry != nullptr &&
                                 At<void*>(entry, 0x4) != nullptr;
                        break;
                    }
                }
            }
            if (carbon) {
                reinterpret_cast<::nfs::render::SceneModel*>(model)->AttachReplacementTextureTable(info + 0x5a8, 0x49);
                At<int>(info, 0xf8) = 1;
            } else {
                reinterpret_cast<::nfs::render::SceneModel*>(model)->AttachReplacementTextureTable(info + 0x23c, 0x49);
                At<int>(info, 0xf8) = 0;
            }
        }
        // The original's byte table at 0x00755E1C (cases 0x00755AA2 and
        // 0x00755AE8); a mask here would put a number inside the image
        // range into the code.
        if (part <= 0x3f && kWidens_755800[part] != 0) {
            void* const model = reinterpret_cast<void*>(
                Model_755800(info, part, At<int>(info, 0x1628)) & ~3u);
            if (model != nullptr) {
                float low[4];
                float high[4];
                reinterpret_cast<::nfs::render::SceneModel*>(model)->GetBoundingBox(low, high);
                ::nfs::Named<Rebuild755800MergeFn>(&::nfs::math::MergeRangeWithRange)(
                    &At<float>(info, 0x90), &At<float>(info, 0xa0), low,
                    high);
            }
        }
    }

    for (int lod = At<int>(info, 0x1628); lod <= At<int>(info, 0x162c);
         ++lod) {
        void* const first =
            reinterpret_cast<void*>(Model_755800(info, 0x42, lod) & ~3u);
        if (first != nullptr &&
            (Model_755800(info, 0x43, lod) & ~3u) == 0) {
            unsigned char* const model = Build_755800(
                Model_755800(info, 0x43, lod), At<unsigned>(first, 0x8));
            if (model != nullptr) {
                reinterpret_cast<::nfs::render::SceneModel*>(model)->AttachReplacementTextureTable(info + 0x23c, 0x49);
            }
        }
        void* const second =
            reinterpret_cast<void*>(Model_755800(info, 0x18, lod) & ~3u);
        if (second != nullptr &&
            (Model_755800(info, 0x22, lod) & ~3u) == 0) {
            unsigned char* const model = Build_755800(
                Model_755800(info, 0x22, lod), At<unsigned>(second, 0x8));
            if (model != nullptr) {
                reinterpret_cast<::nfs::render::SceneModel*>(model)->AttachReplacementTextureTable(info + 0x23c, 0x49);
            }
        }
    }

    const int lowest = At<int>(info, 0x1628);
    void* const front = reinterpret_cast<void*>(
        Model_755800(info, 0x42, lowest) & ~3u);
    void* const rear = reinterpret_cast<void*>(
        Model_755800(info, 0x43, lowest) & ~3u);
    if (front != nullptr) {
        float low[4];
        float high[4];
        reinterpret_cast<::nfs::render::SceneModel*>(front)->GetBoundingBox(low, high);
        At<float>(info, 0x120) = Extent_755800(high[1], low[1]);
        At<float>(info, 0x128) =
            Extent_755800(high[0], low[0]) * NFS_OBJ(sharedGeneralHalf);
    }
    if (rear != nullptr) {
        float low[4];
        float high[4];
        reinterpret_cast<::nfs::render::SceneModel*>(rear)->GetBoundingBox(low, high);
        volatile float depth = Extent_755800(high[1], low[1]);
        At<float>(info, 0x12c) = depth;
        At<float>(info, 0x124) = depth;
        At<float>(info, 0x12c) =
            Extent_755800(high[0], low[0]) * NFS_OBJ(sharedGeneralHalf);
    }

    const long double sum_x =
        Wide(At<float>(info, 0x90)) + At<float>(info, 0xa0);
    volatile float sum_y = Wide(At<float>(info, 0x94)) + At<float>(info, 0xa4);
    volatile float sum_z = Wide(At<float>(info, 0x98)) + At<float>(info, 0xa8);
    const float half_z = Wide(sum_z) * NFS_OBJ(sharedGeneralHalf);
    At<float>(info, 0xb8) = half_z;
    At<float>(info, 0xb0) = sum_x * NFS_OBJ(sharedGeneralHalf);
    At<float>(info, 0xb4) = Wide(sum_y) * NFS_OBJ(sharedGeneralHalf);

    void* const body = At<void*>(ride, 0x48);
    void* first = nullptr;
    void* second = nullptr;
    void* third = nullptr;
    if (body != nullptr) {
        const unsigned solidKey = ::nfs::car::CarPartNameResolver::ForPart(
            static_cast<const ::nfs::car::CarPart*>(body), 0, At<int>(info, 0x1628));
        void* const solid = ::nfs::file::SolidSectionRegistry::Find(solidKey, nullptr);
        if (solid != nullptr) {
            first = ::nfs::Named<Rebuild755800FindFn>(&::nfs::render::Find_4fbac0)(solid,
                                                            0xc93b73fdu);
            At<void*>(info, 0x1284) = first;
            second = ::nfs::Named<Rebuild755800FindFn>(&::nfs::render::Find_4fbac0)(solid,
                                                             0xf0a9f3cfu);
            At<void*>(info, 0x1288) = second;
            third = ::nfs::Named<Rebuild755800FindFn>(&::nfs::render::Find_4fbac0)(solid,
                                                            0x90c81258u);
            At<void*>(info, 0x128c) = third;
        } else {
            At<void*>(info, 0x1284) = nullptr;
            At<void*>(info, 0x1288) = nullptr;
            At<void*>(info, 0x128c) = nullptr;
        }
    } else {
        At<void*>(info, 0x1284) = nullptr;
        At<void*>(info, 0x1288) = nullptr;
        At<void*>(info, 0x128c) = nullptr;
    }

    unsigned char* const paint = At<unsigned char*>(ride, 0xf8);
    const bool plain = paint == nullptr || (paint[5] & 0xe0) == 0;
    for (int lod = At<int>(info, 0x1628); lod <= At<int>(info, 0x162c);
         ++lod) {
        unsigned& slot = Model_755800(info, 0x2d, lod);
        slot = (slot & ~3u) | (plain ? 1u : 0u);
    }
    return ::nfs::car::SetCarPartRange(reinterpret_cast<::nfs::car::CarPartGrid*>(info), 0, 0x2e, 0x33);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00755800, nfs::world::Rebuild_755800);
NFS_DIAGNOSTIC_CODE(0x00755800, nfs::world::Rebuild_755800);
