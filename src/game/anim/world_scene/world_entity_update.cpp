#include "game/anim/world_scene/world_entity.h"
#include "game/world/roads/trackstreamer.h"
#include "game/anim/world_scene/animation_space.h"
#include "game/anim/controllers/world_controller.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {
namespace {
using Step = void NFS_THISCALL(void*, unsigned);
}
void** CWorldAnimEntity::PrepareRewind() {
    CWorldAnimCtrl* const held = controller;
    if (held != nullptr) held->SeekWord(0);
    return table;
}
void CWorldAnimEntity::Rewind(unsigned elapsedWord) {
    void** const heldTable = PrepareRewind();
    auto* const step = *reinterpret_cast<Step* volatile*>(reinterpret_cast<unsigned>(heldTable) + 0x18u);
    step(this, elapsedWord);
}
void CWorldAnimEntity::Update(unsigned elapsedWord) { UpdateArgument(elapsedWord); }
void CWorldAnimEntity::UpdateArgument(const volatile unsigned& elapsedWord) {
    WorldEntityContext* const heldContext = context;
    if (heldContext != nullptr) {
        WorldEntityVisibility* const visibility = heldContext->visibility;
        if (visibility != nullptr) {
            const int number = visibility->index;
            auto* const bits = static_cast<unsigned char*>(static_cast<volatile ::nfs::world::TrackStreamer&>(
                ::nfs::world::TrackStreamer::Current()).field_84c);
            const unsigned char enabled = bits[number >> 3];
            if ((enabled & (1u << (number & 7))) == 0) {
                WorldEntityModel* const hidden = model;
                if (hidden != nullptr) hidden->visible = 0;
                return;
            }
        }
    }
    WorldEntityModel* const heldModel = model;
    if (heldModel != nullptr) {
        CWorldAnimCtrl* const heldController = controller;
        if (heldController->playbackState != 0) heldModel->visible = 1;
    }
    CWorldAnimCtrl* const heldController = controller;
    if (heldController == nullptr) return;
    const unsigned elapsed = elapsedWord;
    heldController->AdvanceWord(elapsed);
    WorldEntityContext* const currentContext = context;
    if (currentContext == nullptr || currentContext->visibility == nullptr) return;
    controller->UpdatePose();
    WorldEntitySpace* const heldSpace = spaceNode;
    CWorldAnimCtrl* const currentController = controller;
    unsigned char* const matrices = currentController->matrices;
    alignas(16) math::Matrix4 scratch;
    heldSpace->transform.CopyTo(scratch);
    WorldEntitySpace* const dirtySpace = spaceNode;
    dirtySpace->poseDirty = 0;
    WorldEntitySpace* const targetSpace = spaceNode;
    reinterpret_cast<AnimationSpace*>(targetSpace)->SetTransform(
        *reinterpret_cast<const math::Matrix4*>(matrices + 0x40));
}
}  // namespace nfs::anim
