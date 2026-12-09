#include "game/render/geometry/render_pools.h"
#include "game/race/icons/world_icon_assets.h"
#include "game/world/original_data/world_object_slots.h"
#include "game/math/scalar/fixed_point16_scale.h"
#include "game/world/scenery/visible_section_directory.h"
#include "game/math/vectors/vector_constants.h"
#include "game/world/roads/trackstreamer.h"
#include "game/world/spatial/wgrid_publication.h"
#include "game/render/particles/emittergroup.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/race/icons/world_icon.h"

#include "core/original.h"
#include "core/x87.h"
#include "game/world/collision/wcollisionmgr.h"

#include <cstring>
#include "game/memory/pools/fast_memory.h"
#include "game/memory/pools/objpool.h"
#include "game/world/legacy/visiblesectionmanager.h"
#include "game/world/render/world_model.h"
#include "game/race/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void* eRotateZ(void* result, const void* source, unsigned angle);
}
namespace nfs::file {
}

namespace nfs::render {
void NFS_THISCALL Destroy_5094c0(void* self);
}  // namespace nfs::render
namespace nfs::world {
int NFS_THISCALL AlternateNumber_7236e0(void* self, int number);
}  // namespace nfs::world
namespace nfs::race {
namespace {

template<class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// FindRegion returns a list record whose signed section number is at +0xc.
struct __attribute__((may_alias)) SectionResult {
    unsigned char unk_00[0xc];
    short number;
};
static_assert(offsetof(SectionResult, number) == 0xc);

void ResetPosition(WorldIcon& icon) {
    icon.positionWords[0] = ::nfs::math::vectorConstants.ZeroVectorBits(0);
    icon.positionWords[1] = ::nfs::math::vectorConstants.ZeroVectorBits(1);
    icon.positionWords[2] = ::nfs::math::vectorConstants.ZeroVectorBits(2);
}

}  // namespace

WorldIcon* WorldIcon::Construct(void* storage, unsigned short iconKind,
                                 const unsigned* position, float angle) {
    auto* const icon = static_cast<WorldIcon*>(storage);
    const long double scaled = static_cast<long double>(angle) *
        Global<float>(::nfs::math::FixedPoint16ScaleAddress());
    // The angle can alias the record being initialized. Keep the wide product
    // before its first store, and postpone integer narrowing until after XYZ.
    __asm__ volatile("" : : "t"(scaled) : "memory");
    icon->kind = iconKind;
    icon->flags = 0;
    icon->model = nullptr;
    icon->group = nullptr;
    icon->section = -1;
    icon->alternate = -1;
    const unsigned x = position[0];
    const unsigned y = position[1];
    const unsigned z = position[2];
    icon->positionWords[0] = x;
    icon->positionWords[1] = y;
    icon->positionWords[2] = z;
    icon->heading = static_cast<short>(::nfs::math::IntegerConversion::ToInt32(scaled) / 360);
    icon->FindSection();
    return icon;
}

void WorldIcon::UpdateTransform() {
    if ((*reinterpret_cast<const unsigned char*>(&flags) & 4u) == 0) {
        return;
    }
    const unsigned position[3] = {
        positionWords[0], positionWords[1], positionWords[2]};
    const unsigned rotation = static_cast<unsigned short>(heading);
    alignas(16) float matrix[16] = {
        1.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f};
    math::eRotateZ(matrix, matrix, rotation);
    // Position is transported as three words, without consuming NaNs in x87.
    std::memcpy(matrix + 12, position, sizeof(position));
    matrix[15] = 1.0f;
    if (model != nullptr) {
        model->SetMatrix(matrix);
        if ((*reinterpret_cast<const unsigned char*>(&flags) & 8u) == 0) {
            model->hasTransform = 0;
        }
    }
    if (group != nullptr) {
        reinterpret_cast<::nfs::render::EmitterGroup*>(group)->SetTransform(matrix);
    }
}

void WorldIcon::DropToGround(WorldIcon* icon) {
    if (::nfs::world::PublishedWGrid().activeGrid == nullptr ||
        (*reinterpret_cast<const unsigned char*>(&icon->flags) & 0x20u) != 0) {
        return;
    }
    float height;
    std::memcpy(&height, &icon->positionWords[2], sizeof(height));
    if (height != Global<float>(NFS_AT(sharedFloatZero))) {
        return;
    }
    float y;
    std::memcpy(&y, &icon->positionWords[1], sizeof(y));
    long double mirrored = -static_cast<long double>(y);
    // Original FCHS/FSTP consumes y numerically, including signalling NaNs.
    __asm__ volatile("" : "+t"(mirrored));
    const unsigned z = icon->positionWords[2];
    const unsigned x = icon->positionWords[0];
    const float probeY = static_cast<float>(mirrored);
    unsigned probe[7] = {0, 0, 3, x, 0, z, x};
    std::memcpy(probe + 4, &probeY, sizeof(probeY));
    if (world::WCollisionMgr::HeightAtPoint(
            reinterpret_cast<const float*>(probe + 4),
            reinterpret_cast<float*>(probe), nullptr) == 0) {
        return;
    }
    *reinterpret_cast<unsigned char*>(&icon->flags) |= 0x20u;
    icon->positionWords[2] = probe[0];
    icon->UpdateTransform();
}

void WorldIcon::ReleaseView() {
    const bool wasShown =
        (*reinterpret_cast<const unsigned char*>(&flags) & 8u) != 0;
    if (model != nullptr) {
        model->hasTransform = 0;
    }
    if (group != nullptr) {
        reinterpret_cast<::nfs::render::EmitterGroup*>(group)->DisableEmission();
    }
    render::EmitterGroup* const heldGroup = group;
    *reinterpret_cast<unsigned char*>(&flags) &= 0xf7u;
    if (heldGroup != nullptr) {
        render::Destroy_5094c0(heldGroup);
        Global<memory::ObjPool*>(::nfs::render::kEmitterGroupPool.Address())->ReleaseObject(heldGroup);
        group = nullptr;
    }
    if (wasShown) {
        ShowIfActive();
    }
}

void WorldIcon::Activate() {
    const unsigned iconKind = kind;
    const WorldIconAsset& descriptor = IconAssets().icons[iconKind];
    if (iconKind == 0xb) {
        DropToGround(this);
    }
    if (model == nullptr && descriptor.modelKey != 0) {
        model = CreateModel(descriptor.modelKey);
    }
    if (group == nullptr && descriptor.emitterKey != 0) {
        group = SpawnEmitter(descriptor.emitterKey);
    }
    unsigned short heldFlags = flags;
    if ((heldFlags & 4u) == 0) {
        ++Global<unsigned>(NFS_AT(bss_0091E018));
    }
    heldFlags |= 4u;
    flags = heldFlags;
    if ((heldFlags & 0x40u) != 0) {
        flags = (heldFlags & 0xffbfu) | 1u;
    }
}

void WorldIcon::ShowIfActive() {
    if ((*reinterpret_cast<const unsigned char*>(&flags) & 4u) != 0) {
        Show();
    }
}

void WorldIcon::Show() {
    UpdateTransform();
    world::WorldModel* const heldModel = model;
    if (heldModel != nullptr) {
        heldModel->renderLightContext = 1;
        model->hasTransform = 1;
    }
    if (group != nullptr) {
        reinterpret_cast<::nfs::render::EmitterGroup*>(group)->EnableEmission();
    }
    *reinterpret_cast<unsigned char*>(&flags) |= 8u;
}

void WorldIcon::Hide() {
    if (model != nullptr) {
        model->hasTransform = 0;
    }
    if (group != nullptr) {
        reinterpret_cast<::nfs::render::EmitterGroup*>(group)->DisableEmission();
    }
    *reinterpret_cast<unsigned char*>(&flags) &= 0xf7u;
}

void WorldIcon::FindSection() {
    if (section >= 0) {
        return;
    }
    auto& sections = ::nfs::world::VisibleSectionManager::Shared();
    if (sections.field_54 == nullptr) {
        return;
    }
    unsigned point[2];
    point[1] = positionWords[1];
    point[0] = positionWords[0];
    const auto* found = static_cast<const SectionResult*>(world::FindVisibleSectionRegion(
        &sections, reinterpret_cast<const float*>(point)));
    if (found == nullptr) {
        return;
    }
    const short number = found->number;
    section = number;
    alternate = static_cast<short>(world::AlternateNumber_7236e0(
        &::nfs::world::TrackStreamer::Current(), number));
}

void WorldIcon::Unspawn() {
    if (model != nullptr) {
        model->hasTransform = 0;
    }
    if (group != nullptr) {
        reinterpret_cast<::nfs::render::EmitterGroup*>(group)->DisableEmission();
    }
    *reinterpret_cast<unsigned char*>(&flags) &= 0xf7u;

    // Each preceding callback can replace the member or its pool.
    world::WorldModel* const heldModel = model;
    if (heldModel != nullptr) {
        heldModel->Destroy();
        Global<memory::ObjPool*>(NFS_AT(worldModelPool))->ReleaseObject(heldModel);
        model = nullptr;
    }
    render::EmitterGroup* const heldGroup = group;
    if (heldGroup != nullptr) {
        render::Destroy_5094c0(heldGroup);
        Global<memory::ObjPool*>(::nfs::render::kEmitterGroupPool.Address())->ReleaseObject(heldGroup);
        group = nullptr;
    }
    const unsigned short heldFlags = flags;
    if ((heldFlags & 4u) != 0) {
        --Global<unsigned>(NFS_AT(bss_0091E018));
    }
    flags = heldFlags & 0xfffbu;
}

void WorldIcon::Reset() {
    Unspawn();
    ResetPosition(*this);
    heading = 0;
    kind = 0;
    flags = 0;
    model = nullptr;
    group = nullptr;
    section = -1;
    alternate = -1;
}

WorldIcon* WorldIcon::Destroy(unsigned deleteFlags) {
    Unspawn();
    ResetPosition(*this);
    // The deleting entry publishes the two sections before clearing the rest.
    section = -1;
    alternate = -1;
    heading = 0;
    kind = 0;
    flags = 0;
    model = nullptr;
    group = nullptr;
    if ((deleteFlags & 1u) != 0) {
        memory::FastMem::Global().Free(this, sizeof(WorldIcon), nullptr);
    }
    return this;
}

}  // namespace nfs::race
