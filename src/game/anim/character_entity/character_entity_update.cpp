#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/world/spatial/spacenode.h"
#include "game/world/collision/wcollisionmgr.h"
#include "game/anim/character_entity/character_entity.h"
#include "game/anim/character_entity/character_entity_ground_clearance.h"
#include "game/anim/controllers/character_controller.h"
#include "core/original.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {
namespace {
using AliasedFloat = float __attribute__((may_alias));
using AliasedWord = unsigned __attribute__((may_alias));
float volatile& Constant(unsigned address) { return *reinterpret_cast<float volatile*>(address); }
const volatile AliasedFloat& FloatCell(const volatile unsigned& word) { return *reinterpret_cast<const volatile AliasedFloat*>(&word); }
using Multiply = void(void*, const void*, const void*);
}
void CBasicCharacterAnimEntity::Update(unsigned elapsedWord) { UpdateArgument(elapsedWord); }
void CBasicCharacterAnimEntity::UpdateArgument(const volatile unsigned& elapsedWord) {
    CAnimCtrl* const initial = controller;
    if (initial == nullptr) return;
    CharacterEntitySpace* const initialSpace = spaceNode;
    const unsigned previous[3] = {initialSpace->positionWords[0], initialSpace->positionWords[1], initialSpace->positionWords[2]};
    const unsigned step = elapsedWord;
    initial->AdvanceWord(step);
    controller->UpdatePose(1);
    CAnimCtrl* const current = controller;
    const unsigned char controlFlags = *reinterpret_cast<const volatile unsigned char*>(&current->flags);
    unsigned char* const frame = current->matrices;
    CharacterEntitySpace* const captured = spaceNode;
    if ((controlFlags & 1u) != 0) {
        captured->poseFrame = frame;
        if (groundSnapEnabled != 0) UpdateGround();
        else ApplyFrame(frame, captured, true);
    } else ApplyFrame(frame, captured, false);
    UpdateVelocity(elapsedWord, previous);
}
void CBasicCharacterAnimEntity::ApplyFrame(unsigned char* frame, CharacterEntitySpace* captured,
                                          bool followsFrame) {
    alignas(16) math::Matrix4 held, product;
    if (followsFrame) {
        // Native reloads the node here, then intentionally discards the product.
        CharacterEntitySpace* const source = spaceNode;
        source->transform.CopyTo(held);
        CodeAt<Multiply>(0x0045ecf0u)(&product, &held, frame + 0x40u);
    } else {
        captured->transform.CopyTo(held);
        spaceNode->poseFrame = nullptr;
        auto* const words = reinterpret_cast<volatile AliasedWord*>(&product);
        for (unsigned index = 0; index != 16; ++index)
            words[index] = (index == 0 || index == 5 || index == 10 || index == 15) ? 0x3f800000u : 0u;
        CodeAt<Multiply>(0x0045ecf0u)(&product, &held, frame + 0x40u);
    }
    CharacterEntitySpace* const destination = spaceNode;
    (followsFrame ? held : product).CopyTo(destination->transform);
    if (destination->dirty == 0) ::nfs::world::SpaceNode::MarkSubtreeDirty(reinterpret_cast<::nfs::world::SpaceNode*>(destination));
}
void CBasicCharacterAnimEntity::UpdateGround() {
    alignas(16) float direction[4];
    FindWorldBonePosition(1, direction);
    CharacterEntitySpace* const held = spaceNode;
    if (held->dirty != 0) ::nfs::world::SpaceNode::UpdateWorldPlacement(reinterpret_cast<::nfs::world::SpaceNode*>(held));
    const long double x = *reinterpret_cast<const volatile float*>(&direction[0]);
    asm volatile("" :: "t"(x) : "memory");
    const unsigned baseWord = held->baseHeightWord;
    const long double y = *reinterpret_cast<const volatile float*>(&direction[1]);
    *reinterpret_cast<volatile float*>(&direction[0]) = static_cast<float>(-y);
    const long double z = *reinterpret_cast<const volatile float*>(&direction[2]);
    *reinterpret_cast<volatile float*>(&direction[2]) = static_cast<float>(x);
    const long double raisedZ = z + Constant(NFS_AT(earlySharedFloatTwo));
    asm volatile("" :: "t"(raisedZ) : "memory");
    volatile unsigned manager[2];
    manager[0] = 0;
    manager[1] = 3;
    *reinterpret_cast<volatile float*>(&direction[1]) = static_cast<float>(raisedZ);
    float distance;
    if (world::WCollisionMgr::HeightAtPoint(direction, &distance, nullptr) == 0) return;
    if (groundHeightKnown != 0) {
        const long double first = *reinterpret_cast<const volatile float*>(&distance) * static_cast<long double>(Constant(NFS_AT(sharedGeneralHalf)));
        asm volatile("" :: "t"(first) : "memory");
        const long double old = groundHeight;
        const long double second = old * Constant(NFS_AT(sharedGeneralHalf));
        groundHeight = static_cast<float>(first + second);
    } else {
        groundHeightWord = *reinterpret_cast<const volatile AliasedWord*>(&distance);
        groundHeightKnown = 1;
    }
    const long double height = groundHeight;
    asm volatile("" :: "t"(height) : "memory");
    CharacterEntitySpace* const moved = spaceNode;
    const long double correction = height - FloatCell(baseWord);
    const long double raised = correction + moved->position[2];
    moved->position[2] = static_cast<float>(raised + detail::GroundClearance());
}
void CBasicCharacterAnimEntity::UpdateVelocity(const volatile unsigned& elapsedWord, const unsigned* previous) {
    const long double compared = FloatCell(elapsedWord);
    if (!(compared > Constant(NFS_AT(sharedGeometryEpsilon)))) return;
    CharacterEntitySpace* const moved = spaceNode;
    const long double x = moved->position[0];
    asm volatile("" :: "t"(x) : "memory");
    const unsigned z = moved->positionWords[2];
    const long double y = moved->position[1];
    const volatile float stepX = static_cast<float>(x - FloatCell(previous[0]));
    const volatile float stepY = static_cast<float>(y - FloatCell(previous[1]));
    const long double stepZ = static_cast<long double>(FloatCell(z)) - FloatCell(previous[2]);
    asm volatile("" :: "t"(stepZ) : "memory");
    const long double one = Constant(NFS_AT(sharedUnitAndBaseInterface));
    const volatile float over = static_cast<float>(one / FloatCell(elapsedWord));
    const long double rateX = static_cast<long double>(stepX) * over;
    asm volatile("" :: "t"(rateX) : "memory");
    const long double rateY = static_cast<long double>(stepY) * over;
    asm volatile("" :: "t"(rateY) : "memory");
    const volatile float rateZ = static_cast<float>(stepZ * over);
    moved->velocityWords[2] = *reinterpret_cast<const volatile AliasedWord*>(&rateZ);
    moved->velocity[0] = static_cast<float>(rateX);
    moved->velocity[1] = static_cast<float>(rateY);
    if (moved->dirty == 0) ::nfs::world::SpaceNode::MarkSubtreeDirty(reinterpret_cast<::nfs::world::SpaceNode*>(moved));
}
}  // namespace nfs::anim
