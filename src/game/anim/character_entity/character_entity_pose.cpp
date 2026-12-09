#include "game/math/vectors/vector_transform.h"
#include "game/world/spatial/spacenode.h"
#include "game/anim/character_entity/character_entity.h"
#include "game/anim/controllers/character_controller.h"
#include "core/original.h"

namespace nfs::anim {
namespace {
using BuildMatrix = void(void*, const void*);
using MultiplyMatrices = void(void*, const void*, const void*);
struct __attribute__((may_alias)) BoneSource {
    unsigned char unknown00[0x24];
    unsigned char* volatile records;
};
using RawWord = unsigned __attribute__((may_alias));
}
void CBasicCharacterAnimEntity::FindWorldBonePosition(int index, float* output) {
    const volatile unsigned words[2] = {static_cast<unsigned>(index), reinterpret_cast<unsigned>(output)};
    FindWorldBonePositionArguments(words);
}
void CBasicCharacterAnimEntity::FindWorldBonePositionArguments(const volatile unsigned* words) {
    alignas(16) math::Matrix4 product, built, body;
    CharacterEntitySpace* const held = spaceNode;
    if (held->dirty != 0) ::nfs::world::SpaceNode::UpdateWorldPlacement(reinterpret_cast<::nfs::world::SpaceNode*>(held));
    held->worldTransform.CopyTo(body);
    const unsigned index = words[0];
    CAnimCtrl* const rig = controller;
    auto* const source = static_cast<BoneSource*>(rig->poseSource);
    unsigned char* const matrices = rig->matrices;
    unsigned char* const records = source->records;
    CodeAt<BuildMatrix>(0x0045e300u)(&built, records + index * 0x70u + 0x40u);
    CodeAt<MultiplyMatrices>(0x0045ecf0u)(&product, matrices + (index << 6), &built);
    auto* const output = reinterpret_cast<volatile RawWord*>(words[1]);
    const long double x = *reinterpret_cast<const volatile float*>(&product.rows[3][0]);
    asm volatile("" :: "t"(x) : "memory");
    const unsigned y = *reinterpret_cast<const volatile RawWord*>(&product.rows[3][1]);
    *reinterpret_cast<volatile float*>(output) = static_cast<float>(x);
    const unsigned z = *reinterpret_cast<const volatile RawWord*>(&product.rows[3][2]);
    output[1] = y;
    output[2] = z;
    void* const destination = reinterpret_cast<void*>(reinterpret_cast<unsigned>(output));
    ::nfs::math::eMulVector3(destination, &body, destination);
}
}  // namespace nfs::anim
