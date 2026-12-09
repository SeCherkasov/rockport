#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/world/original_data/world_object_slots.h"
#include "game/world/spatial/spacenode.h"
#include "platform/debug_break.h"
#include "game/world/collision/wcollisionmgr.h"
#include "game/memory/pools/slotpool.h"
#include "game/anim/character_entity/character_entity.h"
#include "game/anim/character_entity/character_entity_ground_clearance.h"
#include "game/anim/skeleton/skeleton.h"
#include "game/anim/world_scene/animation_space.h"
#include "game/anim/controllers/character_controller.h"
#include "game/anim/controllers/animation_part.h"
#include "game/math/matrices/matrix.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/runtime/original_data/objects.h"
#include <cstring>

namespace nfs::anim {
namespace {
template<class T> T volatile& Global(unsigned address) { return *reinterpret_cast<T volatile*>(address); }
using AliasedFloat = float __attribute__((may_alias));
float volatile& Constant(unsigned address) { return *reinterpret_cast<float volatile*>(address); }
using Reset = void NFS_THISCALL(void*);
using Allocate = void*(void*);
using ConstructModel = void* NFS_THISCALL(void*, void*, const unsigned*, unsigned char);
using FreeModel = void(void*);
using Range = void NFS_THISCALL(void*, int, int);
using Hash = unsigned(const char*);
unsigned Word(const float& value) { unsigned result; std::memcpy(&result, &value, 4); return result; }
}

// 8699E0 frees the saved model allocation, rather than the current model field.
struct CBasicCharacterAnimEntity::Configuration {
    CBasicCharacterAnimEntity* entity;
    const volatile unsigned* words;
    CharacterEntityDefinition* volatile description;
    void* volatile allocation;
    volatile int stage;
    static void Construct(void* payload) {
        auto& state = *static_cast<Configuration*>(payload);
        void* const pool = Global<void*>(NFS_AT(worldModelPool));
        void* const allocation = reinterpret_cast<::nfs::memory::SlotPool*>(pool)->Allocate();
        state.allocation = allocation;
        CharacterEntityDefinition* const description = reinterpret_cast<CharacterEntityDefinition*>(state.words[0]);
        state.description = description;
        state.stage = 0;
        void* result = nullptr;
        if (allocation != nullptr) {
            CharacterEntitySpace* const space = state.entity->spaceNode;
            result = CodeAt<ConstructModel>(0x0075a400u)(allocation, space, description->modelNames, 1);
        }
        state.entity->model = result;
        void* const controllerPool = Global<void*>(NFS_AT(data_0090D9DC));
        state.stage = -1;
        state.entity->CreateController(description, controllerPool);
    }
    static void Unwind(void* payload) {
        auto& state = *static_cast<Configuration*>(payload);
        if (state.stage >= 0) {
            state.stage = -1;
            CodeAt<FreeModel>(0x00446570u)(state.allocation);
        }
    }
};
bool CBasicCharacterAnimEntity::Configure(CharacterEntityDefinition* description, void* parent) {
    const volatile unsigned words[2] = {reinterpret_cast<unsigned>(description), reinterpret_cast<unsigned>(parent)};
    return ConfigureArguments(words);
}
bool CBasicCharacterAnimEntity::ConfigureArguments(const volatile unsigned* words) {
    void** const capturedTable = table;
    auto* const reset = *reinterpret_cast<Reset* volatile*>(reinterpret_cast<unsigned>(capturedTable) + 8u);
    reset(this);
    auto* const initial = reinterpret_cast<CharacterEntityDefinition*>(words[0]);
    key = initial->key;
    flags = initial->flags;
    [[maybe_unused]] const unsigned unused = initial->unknown08;
    CreateSpace(words);
    Configuration state{this, words, nullptr, nullptr, -1};
    platform::RunWithRuntimeCleanup(Configuration::Construct, Configuration::Unwind, &state);
    CharacterEntityDefinition* const description = state.description;
    void* part;
    volatile bool started = false;
    if (!BindChannels(description, part, started)) return false;
    CAnimCtrl* const held = controller;
    if (held->channelReady == 0) return false;
    if (held != nullptr) {
        if ((*reinterpret_cast<const volatile unsigned char*>(&description->options) & 0x40u) != 0) {
            const int last = description->lastFrame;
            const int first = description->firstFrame;
            CodeAt<Range>(0x00445cd0u)(held, first, last);
        }
        CAnimCtrl* const current = controller;
        const long double span = description->firstBlendSpan;
        asm volatile("" :: "t"(span) : "memory");
        const unsigned oldFlags = current->flags;
        current->firstBlendSpan = static_cast<float>(span);
        current->flags = oldFlags | 0x80u;
    }
    CAnimCtrl* const checked = controller;
    if (checked != nullptr && checked->flags == 8u) ::nfs::platform::BreakIntoDebugger();
    ConfigureGround();
    if (started && controller != nullptr && part != nullptr) {
        if (static_cast<CAnimPart*>(part)->boneCount == 0x30u) {
            const unsigned hash = CodeAt<Hash>(0x00460bf0u)(reinterpret_cast<const char*>(NFS_AT(rdata_00893884)));
            attachmentKind = (description->skeleton == hash ? 1 : 0) + 2;
        } else attachmentKind = -1;
    }
    return true;
}
void CBasicCharacterAnimEntity::CreateSpace(const volatile unsigned* words) {
    CharacterEntitySpace* const made = reinterpret_cast<CharacterEntitySpace*>(world::SpaceNode::Create(nullptr));
    void* const parent = reinterpret_cast<void*>(words[1]);
    spaceNode = made;
    ::nfs::world::SpaceNode::SetParent(
        reinterpret_cast<::nfs::world::SpaceNode*>(made), parent);
    const unsigned nodeFlags = flags;
    CharacterEntitySpace* const current = spaceNode;
    current->flags = nodeFlags;
    auto* const description = reinterpret_cast<CharacterEntityDefinition*>(words[0]);
    CharacterEntitySpace* const held = spaceNode;
    description->transform.CopyTo(held->transform);
    if (held->dirty == 0) ::nfs::world::SpaceNode::MarkSubtreeDirty(reinterpret_cast<::nfs::world::SpaceNode*>(held));
}
void CBasicCharacterAnimEntity::CreateController(CharacterEntityDefinition* description, void* pool) {
    void* const allocation = reinterpret_cast<::nfs::memory::SlotPool*>(pool)->Allocate();
    CAnimCtrl* const made = allocation != nullptr ? static_cast<CAnimCtrl*>(allocation)->Initialize() : nullptr;
    CharacterEntitySpace* const heldSpace = spaceNode;
    const long double zero = Constant(NFS_AT(sharedFloatZero));
    asm volatile("" :: "t"(zero) : "memory");
    controller = made;
    const unsigned nodeFlags = heldSpace->flags;
    made->key = nodeFlags;
    CAnimCtrl* const speedTarget = controller;
    const unsigned speed = description->speedWord;
    speedTarget->speedWord = speed;
    CAnimCtrl* const current = controller;
    if (static_cast<long double>(current->speed) == zero) current->speedWord = 0x3f800000u;
}
bool CBasicCharacterAnimEntity::BindChannels(CharacterEntityDefinition* description, void*& part,
                                            volatile bool& started) {
    const unsigned options = description->options;
    unsigned controlFlags = (options & 0x40u) != 0 ? 0x60u : ((options & 0x20u) != 0 ? 0x20u : 0u);
    controlFlags |= (options & 0x10u) != 0 ? 0x10u : 8u;
    controlFlags |= options & 0x780u;
    part = reinterpret_cast<void*>(reinterpret_cast<unsigned>(&controller->poseSource));
    const unsigned named = description->skeleton;
    if (named != 0) {
        void* const skeleton = SkeletonRegistry::Find(named);
        if (skeleton == nullptr) return false;
        static_cast<CAnimPart*>(part)->Initialize(skeleton);
        CAnimCtrl* const current = controller;
        const unsigned oldFlags = current->flags;
        current->flags = controlFlags == 0 ? oldFlags | 0x29u : oldFlags | controlFlags | 1u;
    } else {
        const unsigned defaultHash = Global<unsigned>(NFS_AT(data_0090DCA0));
        void* const skeleton = SkeletonRegistry::Find(defaultHash);
        if (skeleton == nullptr) return false;
        static_cast<CAnimPart*>(part)->Initialize(skeleton);
        CAnimCtrl* const current = controller;
        const unsigned oldFlags = current->flags;
        current->flags = controlFlags == 0 ? oldFlags | 0x2au : oldFlags | controlFlags | 2u;
    }
    for (unsigned index = 0; index != 3; ++index) {
        const unsigned hash = description->channels[index];
        if (hash != 0) controller->AcquireChannel(hash, index);
    }
    if (description->skeleton != 0) {
        const unsigned hash = description->initialChannel;
        if (hash != 0) {
            controller->AcquireChannel(hash, 0);
            CAnimCtrl* const current = controller;
            const long double speed = current->speed;
            asm volatile("" :: "t"(speed) : "memory");
            started = true;
            current->speed = static_cast<float>(speed * Constant(NFS_AT(sharedGeneralHalf)));
        }
    }
    return true;
}
void CBasicCharacterAnimEntity::ConfigureGround() {
    if (groundSnapEnabled == 0) return;
    CAnimCtrl* const current = controller;
    if (current == nullptr) return;
    current->UpdatePose(1);
    alignas(16) float bone[4];
    FindWorldBonePosition(1, bone);
    CharacterEntitySpace* const held = spaceNode;
    if (held->dirty != 0) ::nfs::world::SpaceNode::UpdateWorldPlacement(reinterpret_cast<::nfs::world::SpaceNode*>(held));
    const unsigned baseWord = held->baseHeightWord;
    asm volatile("" ::: "memory");
    const long double boneX = *reinterpret_cast<const volatile float*>(&bone[0]);
    asm volatile("" :: "t"(boneX) : "memory");
    const long double boneY = *reinterpret_cast<const volatile float*>(&bone[1]);
    asm volatile("" :: "t"(boneY) : "memory");
    const unsigned boneZ = Word(bone[2]);
    float point[3];
    point[0] = static_cast<float>(-boneY);
    point[2] = static_cast<float>(boneX);
    std::memcpy(&point[1], &boneZ, 4);
    unsigned manager[2] = {0, 3};
    float height;
    if (world::WCollisionMgr::HeightAtPoint(point, &height, nullptr) != 0) {
        CharacterEntitySpace* const source = spaceNode;
        const unsigned heightWord = Word(height);
        groundHeightWord = heightWord;
        groundHeightKnown = 1;
        math::Matrix4 matrix;
        ::nfs::math::CopyMatrixInto(&matrix, &source->transform);
        const long double correction = static_cast<long double>(groundHeight) - *reinterpret_cast<const volatile AliasedFloat*>(&baseWord);
        asm volatile("" :: "t"(correction) : "memory");
        CharacterEntitySpace* const target = spaceNode;
        matrix.rows[3][2] = static_cast<float>((correction + matrix.rows[3][2]) + detail::GroundClearance());
        reinterpret_cast<AnimationSpace*>(target)->SetTransform(matrix);
    }
}
}  // namespace nfs::anim
