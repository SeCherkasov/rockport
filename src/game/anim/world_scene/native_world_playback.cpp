#include <bit>

#include "game/anim/controllers/world_controller.h"
#include "game/anim/world_scene/world_playback.h"
#include "game/math/calculation.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/vectors/vector_transform.h"
#include "game/world/collision/world_queries.h"

namespace nfs::sweep12 {
void InitTransform_bddf0(void*, const unsigned*);
}

namespace nfs::anim {
namespace {
using AliasWord = unsigned __attribute__((may_alias));
float Quiet(float value) {
    volatile math::Calculation wide = value;
    return static_cast<float>(wide);
}
}  // namespace
// 449970 / 4499A0 keep the scene node's dirty publication after its transform.
void SetPlaybackTransform(WorldPlaybackSpace& space, const math::Matrix4& transform) {
    transform.CopyTo(space.transform);
    if (space.dirty == 0) space.markDirty(space.owner);
}
void SetPlaybackPosition(WorldPlaybackSpace& space, const float* position) {
    const volatile math::Calculation y =
        *static_cast<const volatile float*>(position + 1);
    const volatile math::Calculation z =
        *static_cast<const volatile float*>(position + 2);
    const auto* words = reinterpret_cast<const volatile AliasWord*>(position);
    const unsigned x = words[0];
    space.xWord = x;
    space.y = static_cast<float>(y);
    space.z = static_cast<float>(z);
    if (space.dirty == 0) space.markDirty(space.owner);
}
// 44CA00.
void UpdateWorldPlaybackEntity(WorldPlaybackEntity& entity,
                               const volatile unsigned& elapsedWord,
                               const unsigned char* const volatile& visibilityBits) {
    auto* heldContext = entity.context;
    if (heldContext) {
        auto* visibility = heldContext->visibility;
        if (visibility) {
            const int number = visibility->index;
            const unsigned char* const bits = visibilityBits;
            if (!(bits[number >> 3] & (1u << (number & 7)))) {
                auto* hidden = entity.visible;
                if (hidden) *hidden = 0;
                return;
            }
        }
    }
    auto* heldVisible = entity.visible;
    if (heldVisible) {
        auto* controller = entity.controller;
        if (controller->playbackState != 0) *heldVisible = 1;
    }
    auto* heldController = entity.controller;
    if (!heldController) return;
    const unsigned elapsed = elapsedWord;
    heldController->AdvanceWord(elapsed);
    auto* currentContext = entity.context;
    if (!currentContext || !currentContext->visibility) return;
    entity.controller->UpdatePose();
    auto* heldSpace = entity.space;
    auto* currentController = entity.controller;
    auto* matrices = currentController->matrices;
    alignas(16) math::Matrix4 scratch;
    heldSpace->transform.CopyTo(scratch);
    entity.space->poseDirty = 0;
    SetPlaybackTransform(*entity.space,
                         *reinterpret_cast<const math::Matrix4*>(matrices + 0x40));
}
// 44B470.
void UpdateWorldPlayback(WorldPlayback& world, const volatile unsigned& timeWord) {
    if (world.suppressed != 0 || world.paused != 0) return;
    auto* tree = world.trees.next;
    const unsigned captured = timeWord;
    while (tree != &world.trees) {
        auto& ring = tree->entities;
        for (auto* link = ring.next; link != &ring; link = link->next)
            UpdateWorldPlaybackEntity(*link->entity, captured, world.visibilityBits);
        tree = tree->next;
    }
}
// 44B4F0 returns the live transform rather than a truncated address word.
math::Matrix4* FindPlaybackActorTransform(WorldPlayback& world, const volatile int& id) {
    for (auto* tree = world.trees.next; tree != &world.trees; tree = tree->next) {
        auto& ring = tree->entities;
        for (auto* link = ring.next; link != &ring; link = link->next) {
            auto* entity = link->entity;
            const unsigned key = *entity->key;
            if (key == static_cast<unsigned>(id)) return &entity->space->transform;
        }
    }
    return nullptr;
}
// 44A230: the concrete world-entity rewind seeks zero before its update.
void SetWorldPlaybackTreeTime(WorldPlaybackTree& tree, const volatile unsigned& timeWord,
                              const unsigned char* const volatile& visibilityBits) {
    auto& ring = tree.entities;
    auto* link = ring.next;
    if (link == &ring) return;
    const unsigned captured = timeWord;
    do {
        auto* entity = link->entity;
        auto* controller = entity->controller;
        if (controller) controller->SeekWord(0);
        UpdateWorldPlaybackEntity(*entity, captured, visibilityBits);
        link = link->next;
    } while (link != &ring);
}
// 44A260 / 44A2B0 / 44A300.
void SetWorldPlaybackTreeState(WorldPlaybackTree& tree, int state) {
    auto& ring = tree.entities;
    for (auto* link = ring.next; link != &ring; link = link->next) {
        auto* entity = link->entity;
        auto* controller = entity->controller;
        if (controller) {
            if (state != 1 || controller->playbackState != 1)
                controller->playbackState = state;
            if (state == 0) controller->cursorWord = 0;
        }
        auto* flag = entity->playbackFlag;
        if (flag) *flag = state != 0;
    }
}
// 44A340: compare each wide candidate against the rounded winning duration.
math::Calculation LongestWorldPlaybackDuration(WorldPlaybackTree& tree) {
    volatile float best = -__FLT_MAX__;
    auto& ring = tree.entities;
    math::WithPrecision([&]<class Real> {
        for (auto* link = ring.next; link != &ring; link = link->next) {
            auto* controller = link->entity->controller;
            if (!controller) continue;
            const float length = controller->length;
            const auto numerator =
                math::RoundCalculation<Real>(math::Calculation(length) * .033333335f);
            const float speed = controller->speed, rate = controller->frameRate;
            const auto denominator =
                math::RoundCalculation<Real>(math::Calculation(speed) * rate);
            const auto candidate = math::RoundCalculation<Real>(numerator / denominator);
            if (candidate > best) best = math::StoreCalculation32(candidate);
        }
    });
    const float selected = best;
    return !(selected < 0) ? selected : 0;
}
// 446E80 / 446EB0. Only the loaded X output passes through floating point.
void SetPlaybackOrigin(PlaybackOrigin& origin, const volatile unsigned* position,
                       const volatile unsigned short& heading) {
    origin.position[0] = position[0];
    const unsigned y = position[1];
    const unsigned short angle = heading;
    origin.position[1] = y;
    origin.position[2] = position[2];
    origin.heading = angle;
}
void GetPlaybackOrigin(const PlaybackOrigin& origin, volatile unsigned* position,
                       volatile unsigned short& heading, unsigned char active) {
    if (active) {
        const unsigned first = origin.position[0];
        position[0] = std::bit_cast<unsigned>(Quiet(std::bit_cast<float>(first)));
        position[1] = origin.position[1];
        position[2] = origin.position[2];
        heading = origin.heading;
    } else {
        position[0] = 0;
        position[1] = 0;
        position[2] = 0;
        heading = 0;
    }
}
// 44A3C0: this animation query casts upward by 4000 after the quick lookup.
bool AnimationWorldHeight(const world::WorldQueryScene& scene, const float* point,
                          float* height, float* normal) {
    if (world::QuickWorldHeight(scene, point, height, normal)) return true;
    float segment[8];
    const auto* source = reinterpret_cast<const volatile AliasWord*>(point);
    auto* words = reinterpret_cast<volatile AliasWord*>(segment);
    const unsigned y = source[1], z = source[2], x = source[0];
    words[4] = x;
    math::WithPrecision([&]<class Real> {
        segment[5] = math::StoreCalculation32(math::RoundCalculation<Real>(
            math::Calculation(std::bit_cast<float>(y)) + 4000.0f));
    });
    words[6] = z;
    words[7] = 0x3f800000u;
    words[0] = x;
    words[1] = y;
    words[2] = z;
    words[3] = 0x3f800000u;
    world::CollisionContact contact{};
    world::CheckWorldSegment(scene, 0, segment, contact, 1u);
    if (contact.kind != 1) return false;
    *height = Quiet(std::bit_cast<float>(contact.point[1]));
    // The original requires a writable normal on this fallback tail.
    normal[0] = -Quiet(std::bit_cast<float>(contact.normal[0]));
    normal[1] = -Quiet(std::bit_cast<float>(contact.normal[1]));
    normal[2] = -Quiet(std::bit_cast<float>(contact.normal[2]));
    return true;
}
// 446F00, including initially/finally active reads around the height callback.
void BuildPlaybackOriginMatrices(const PlaybackOrigin& origin,
                                 const world::WorldQueryScene& scene, float* spin,
                                 float* shift, const volatile unsigned& active) {
    auto* spinWords = reinterpret_cast<volatile AliasWord*>(spin);
    auto* shiftWords = reinterpret_cast<volatile AliasWord*>(shift);
    constexpr unsigned diagonal[] = {0, 5, 10, 15};
    for (unsigned i : diagonal) spinWords[i] = 0x3f800000u;
    for (unsigned i = 0; i < 16; ++i)
        if (i % 5) spinWords[i] = 0;
    for (unsigned i : diagonal) shiftWords[i] = 0x3f800000u;
    const unsigned char initiallyActive = static_cast<unsigned char>(active);
    for (unsigned i = 0; i < 16; ++i)
        if (i % 5) shiftWords[i] = 0;
    unsigned turn = 0;
    float offset[3], heading[3], up[3] = {0, 1, 0};
    float x = 0, z = 0;
    unsigned y = 0;
    if (initiallyActive) {
        x = Quiet(std::bit_cast<float>(static_cast<unsigned>(origin.position[0])));
        y = origin.position[1];
        turn = origin.packedTurn ? *origin.packedTurn : origin.heading;
        offset[0] = x;
        z = Quiet(std::bit_cast<float>(static_cast<unsigned>(origin.position[2])));
    } else
        offset[0] = 0;
    reinterpret_cast<AliasWord*>(offset)[1] = y;
    offset[2] = z;
    heading[0] = -Quiet(std::bit_cast<float>(y));
    heading[1] = z;
    heading[2] = x;
    float height = z;
    if (AnimationWorldHeight(scene, heading, &height, up))
        reinterpret_cast<AliasWord*>(offset)[2] = std::bit_cast<unsigned>(height);
    sweep12::InitTransform_bddf0(shift, reinterpret_cast<AliasWord*>(offset));
    const unsigned char finallyActive = static_cast<unsigned char>(active);
    float turned[16];
    for (unsigned i = 0; i < 16; ++i) turned[i] = i % 5 == 0 ? 1.0f : 0.0f;
    if (finallyActive) {
        math::eRotateZ(turned, turned, turn + 0xffffc000u);
        math::CopyMatrix4x4_444fe0(spin, turned);
    }
}
}  // namespace nfs::anim
