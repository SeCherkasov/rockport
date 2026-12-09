#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/anim/character_entity/character_entity.h"
#include "game/render/scene/frame_matrices.h"
#include "game/anim/character_entity/bone_marker_table.h"
#include "game/world/spatial/spacenode.h"
#include "core/original.h"
#include "game/anim/original_data/objects.h"
#include "game/runtime/original_data/objects.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math { void NormalisePlanar(float*, const float*); }

namespace nfs::anim {
namespace {
using AliasedWord = unsigned __attribute__((may_alias));
template<class T> T volatile& Global(unsigned address) { return *reinterpret_cast<T volatile*>(address); }
union MarkerCoordinate { float volatile value; unsigned volatile word; };
struct MarkerVertex {
    union { float volatile coordinates[4]; unsigned volatile words[4]; };
};
struct MarkerBlock {
    MarkerVertex vertices[4];
    unsigned volatile textureWords[8];
    unsigned char unknown60[0x20];
    unsigned volatile colors[4];
    unsigned char unknown90[0x10];
};
static_assert(sizeof(MarkerBlock) == 0xa0);
static_assert(offsetof(MarkerBlock, textureWords) == 0x40);
static_assert(offsetof(MarkerBlock, colors) == 0x80);
using Report = void(const float*);
using Normalize = void(float*, const float*);
using Build = void* NFS_THISCALL(void*);
using Draw = void NFS_THISCALL(void*, const void*, void*, unsigned, int, int);
}

void CBasicCharacterAnimEntity::Render(void* sink, int quiet) {
    const unsigned words[2] = {reinterpret_cast<unsigned>(sink), static_cast<unsigned>(quiet)};
    RenderArguments(words);
}

void CBasicCharacterAnimEntity::RenderArguments(const volatile unsigned* words) {
    if (attachmentKind == 3) {
        float point[4];
        FindWorldBonePosition(Global<int>(NFS_AT(data_008EC30C)), point);
        CodeAt<Report>(0x0073d040u)(point);
    }
    if (Global<int>(NFS_AT(data_008EC2B8)) == 0) return;
    if (markerEnabled == 0) return;
    if (words[1] != 0) return;
    if (Global<void*>(NFS_AT(data_0090D9E8)) == nullptr) return;
    const int kind = attachmentKind;
    if (kind == -1) return;

    float head[4], tail[4];
    FindWorldBonePosition(Global<int>(BoneMarkerRowAddress(kind) + offsetof(BoneMarkerRow, head)), head);
    const int currentKind = attachmentKind;
    FindWorldBonePosition(Global<int>(BoneMarkerRowAddress(currentKind) + offsetof(BoneMarkerRow, tail)), tail);
    auto* const headValues = reinterpret_cast<const volatile float*>(head);
    auto* const tailValues = reinterpret_cast<const volatile float*>(tail);
    const long double tailX = tailValues[0];
    asm volatile("" :: "t"(tailX) : "memory");
    const long double headX = headValues[0];
    float facing[2];
    auto* const facingWords = reinterpret_cast<volatile AliasedWord*>(facing);
    auto* const facingValues = reinterpret_cast<volatile float*>(facing);
    facingWords[0] = 0x3f800000u;
    const volatile bool equalX = headX == tailX;
    facingWords[1] = 0;
    bool equalEnds = equalX;
    if (equalEnds) {
        const long double tailY = tailValues[1];
        asm volatile("" :: "t"(tailY) : "memory");
        const long double headY = headValues[1];
        equalEnds = headY == tailY;
    }
    if (!equalEnds) {
        facingValues[0] = static_cast<float>(static_cast<long double>(headValues[0]) - tailValues[0]);
        facingValues[1] = static_cast<float>(static_cast<long double>(headValues[1]) - tailValues[1]);
        Named<Normalize>(&math::NormalisePlanar)(facing, facing);
    }

    const long double negativeY = -static_cast<long double>(facingValues[1]);
    asm volatile("" :: "t"(negativeY) : "memory");
    const long double baseX = facingValues[0];
    asm volatile("" :: "t"(baseX) : "memory");
    const volatile float shortX = static_cast<float>(static_cast<long double>(facingValues[0]) * Global<float>(NFS_AT(sharedFloatQuarter)));
    const volatile float shortY = static_cast<float>(static_cast<long double>(facingValues[1]) * Global<float>(NFS_AT(sharedFloatQuarter)));
    const volatile float across = static_cast<float>(negativeY * Global<float>(NFS_AT(sharedFloat0p35)));
    const long double along = baseX * Global<float>(NFS_AT(sharedFloat0p35));
    asm volatile("" :: "t"(along) : "memory");
    MarkerCoordinate headLeftX, headLeftY, headRightX, headRightY;
    MarkerCoordinate tailLeftX, tailLeftY, tailRightX, tailRightY;
    headLeftX.value = static_cast<float>((static_cast<long double>(across) + shortX) + headValues[0]);
    headLeftY.value = static_cast<float>((static_cast<long double>(shortY) + along) + headValues[1]);
    headRightX.value = static_cast<float>((static_cast<long double>(shortX) - across) + headValues[0]);
    headRightY.value = static_cast<float>((static_cast<long double>(shortY) - along) + headValues[1]);
    tailLeftX.value = static_cast<float>((static_cast<long double>(tailValues[0]) - shortX) + across);
    tailLeftY.value = static_cast<float>((static_cast<long double>(tailValues[1]) - shortY) + along);
    tailRightX.value = static_cast<float>(static_cast<long double>(tailValues[0]) - (static_cast<long double>(across) + shortX));
    tailRightY.value = static_cast<float>(static_cast<long double>(tailValues[1]) - (along + shortY));

    alignas(16) MarkerBlock block;
    CodeAt<Build>(0x006c0a30u)(&block);
    const math::Matrix4* const placement = world::SpaceNode::WorldPlacement(
        reinterpret_cast<world::SpaceNode*>(spaceNode));
    const long double heightBase = reinterpret_cast<const volatile float*>(placement)[14];
    const unsigned rightX = headRightX.word;
    const long double height = heightBase + Global<float>(NFS_AT(earlySharedFloat0p01));
    asm volatile("" :: "t"(height) : "memory");
    const unsigned rightY = headRightY.word;
    const unsigned leftX = headLeftX.word;
    block.vertices[0].words[0] = rightX;
    block.vertices[0].coordinates[2] = static_cast<float>(height);
    const unsigned leftY = headLeftY.word;
    block.vertices[1].coordinates[2] = static_cast<float>(height);
    block.vertices[0].words[1] = rightY;
    block.vertices[2].coordinates[2] = static_cast<float>(height);
    const unsigned backLeftX = tailLeftX.word;
    block.vertices[3].coordinates[2] = static_cast<float>(height);
    block.vertices[1].words[1] = leftY;
    const unsigned backRightX = tailRightX.word;
    block.vertices[1].words[0] = leftX;
    const unsigned backLeftY = tailLeftY.word;
    block.vertices[2].words[0] = backLeftX;
    const unsigned backRightY = tailRightY.word;
    block.vertices[3].words[0] = backRightX;
    block.vertices[2].words[1] = backLeftY;
    block.vertices[3].words[1] = backRightY;
    block.colors[0] = 0x80808080u;
    block.colors[1] = 0x80808080u;
    block.colors[2] = 0x80808080u;
    block.colors[3] = 0x80808080u;
    block.textureWords[0] = 0;
    block.textureWords[2] = 0x3f800000u;
    block.textureWords[6] = 0;
    block.textureWords[4] = 0x3f800000u;
    block.textureWords[1] = 0;
    block.textureWords[3] = 0;
    void* const surface = Global<void*>(NFS_AT(data_0090D9E8));
    void* const sink = reinterpret_cast<void*>(words[0]);
    block.textureWords[7] = 0x3f800000u;
    block.textureWords[5] = 0x3f800000u;
    CodeAt<Draw>(0x006be750u)(sink, &block, surface,
        reinterpret_cast<unsigned>(::nfs::render::DefaultWorldTransform()), 0, 0);
}
}  // namespace nfs::anim
