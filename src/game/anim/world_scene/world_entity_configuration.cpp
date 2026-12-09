#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/world/original_data/world_object_slots.h"
#include "game/anim/directory/directory.h"
#include "game/world/spatial/spacenode.h"
#include "game/memory/pools/slotpool.h"
#include "game/anim/world_scene/world_entity.h"
#include "game/anim/skeleton/skeleton.h"
#include "game/anim/controllers/animation_part.h"
#include "game/anim/controllers/world_controller.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {
namespace {
template<class T> T volatile& Global(unsigned address) { return *reinterpret_cast<T volatile*>(address); }
using Reset = void NFS_THISCALL(void*);
using Allocate = void*(void*);
using ConstructModel = WorldEntityModel* NFS_THISCALL(void*, void*, const unsigned*, unsigned char);
using FreeModel = void(void*);
using Hash = unsigned(const char*);
using SeededHash = unsigned(const char*, unsigned);
using RandomWord = long double(unsigned, volatile unsigned*);
using RawWord = unsigned __attribute__((may_alias));
float volatile& FloatCell(volatile unsigned& cell) { return *reinterpret_cast<volatile float*>(&cell); }
float volatile& Constant(unsigned address) { return *reinterpret_cast<volatile float*>(address); }
}

// The sole allocation credit reads the original first argument cell, just as
// unwind action 869BD0 does. Normal publication disarms before storing +10.
struct CWorldAnimEntity::Configuration {
    CWorldAnimEntity* entity;
    volatile unsigned* words;
    unsigned names[4];
    void* pool;
    volatile int stage;
    static void Construct(void* payload) {
        auto& state = *static_cast<Configuration*>(payload);
        void* const allocation = reinterpret_cast<::nfs::memory::SlotPool*>(state.pool)->Allocate();
        state.words[0] = reinterpret_cast<unsigned>(allocation);
        state.stage = 0;
        WorldEntityModel* result = nullptr;
        if (allocation != nullptr) {
            WorldEntitySpace* const space = state.entity->spaceNode;
            result = CodeAt<ConstructModel>(0x0075a400u)(allocation, space, state.names, 0);
        }
        state.stage = -1;
        state.entity->model = result;
    }
    static void Unwind(void* payload) {
        auto& state = *static_cast<Configuration*>(payload);
        if (state.stage >= 0) {
            state.stage = -1;
            CodeAt<FreeModel>(0x00446570u)(reinterpret_cast<void*>(state.words[0]));
        }
    }
};

bool CWorldAnimEntity::Configure(WorldEntityDefinition* description, void* parent) {
    volatile unsigned words[2] = {reinterpret_cast<unsigned>(description), reinterpret_cast<unsigned>(parent)};
    return ConfigureArguments(words);
}
bool CWorldAnimEntity::ConfigureArguments(volatile unsigned* words) {
    void** const capturedTable = table;
    auto* const reset = *reinterpret_cast<Reset* volatile*>(reinterpret_cast<unsigned>(capturedTable) + 8u);
    reset(this);
    auto* const description = reinterpret_cast<WorldEntityDefinition*>(words[0]);
    definition = description;
    key = description->key;
    flags = description->flags;
    kind = description->kind;
    CreateSpace(description, words);

    const unsigned name = description->modelName;
    if (name != 0) {
        const unsigned comparison = description->modelComparison;
        const unsigned definitionFlags = description->flags;
        if (comparison != definitionFlags) {
            void* const pool = Global<void*>(NFS_AT(worldModelPool));
            const unsigned variant = description->modelVariant;
            const unsigned skin = description->modelSkin;
            Configuration state{this, words, {name, variant, 0, skin}, pool, -1};
            platform::RunWithRuntimeCleanup(Configuration::Construct, Configuration::Unwind, &state);
        } else model = nullptr;
    } else model = nullptr;
    CreateController(description);
    BindChannels(description, words);
    CWorldAnimCtrl* const held = controller;
    if (held->channelReady == 0 || words[0] == 0) ReleaseController(held);
    CWorldAnimCtrl* const current = controller;
    if (current == nullptr) return true;
    ConfigurePlayback(description, words, current);
    return true;
}
void CWorldAnimEntity::CreateSpace(WorldEntityDefinition* description, volatile unsigned* words) {
    WorldEntitySpace* const created = reinterpret_cast<WorldEntitySpace*>(world::SpaceNode::Create(nullptr));
    void* const parent = reinterpret_cast<void*>(words[1]);
    spaceNode = created;
    ::nfs::world::SpaceNode::SetParent(
        reinterpret_cast<::nfs::world::SpaceNode*>(created), parent);
    const unsigned nodeFlags = flags;
    WorldEntitySpace* const current = spaceNode;
    current->flags = nodeFlags;
    WorldEntitySpace* const held = spaceNode;
    description->transform.CopyTo(held->transform);
    if (held->dirty == 0) ::nfs::world::SpaceNode::MarkSubtreeDirty(reinterpret_cast<::nfs::world::SpaceNode*>(held));
}
void CWorldAnimEntity::CreateController(WorldEntityDefinition* description) {
    const unsigned oldCount = Global<unsigned>(NFS_AT(data_0090DA8C));
    const int peak = Global<int>(NFS_AT(data_0090DA90));
    const unsigned count = oldCount + 1u;
    const bool newPeak = static_cast<int>(count) > peak;
    Global<unsigned>(NFS_AT(data_0090DA8C)) = count;
    if (newPeak) Global<unsigned>(NFS_AT(data_0090DA90)) = count;
    void* const pool = WorldAnimInstanceDirectory::Shared().pools[3];
    void* const allocation = reinterpret_cast<::nfs::memory::SlotPool*>(pool)->Allocate();
    CWorldAnimCtrl* const made = allocation != nullptr ? static_cast<CWorldAnimCtrl*>(allocation)->Initialize() : nullptr;
    WorldEntitySpace* const heldSpace = spaceNode;
    const long double zero = Constant(NFS_AT(sharedFloatZero));
    asm volatile("" :: "t"(zero) : "memory");
    controller = made;
    const unsigned nodeFlags = heldSpace->flags;
    // This word belongs to the observed controller prefix, not a new field.
    *reinterpret_cast<volatile unsigned*>(made->unknown1c) = nodeFlags;
    WorldEntityAnimation* const animation = description->animation;
    CWorldAnimCtrl* const speedTarget = controller;
    const unsigned speed = animation->speedWord;
    speedTarget->speedWord = speed;
    CWorldAnimCtrl* const current = controller;
    if (static_cast<long double>(current->speed) == zero) current->speedWord = 0x3f800000u;

    WorldEntityAnimation* const first = description->animation;
    const long double firstSpan = first->firstBlendSpan;
    asm volatile("" :: "t"(firstSpan) : "memory");
    CWorldAnimCtrl* const firstTarget = controller;
    const unsigned firstFlags = firstTarget->flags;
    firstTarget->firstBlendSpan = static_cast<float>(firstSpan);
    firstTarget->flags = firstFlags | 0x80u;
    WorldEntityAnimation* const second = description->animation;
    const long double secondSpan = second->secondBlendSpan;
    asm volatile("" :: "t"(secondSpan) : "memory");
    CWorldAnimCtrl* const secondTarget = controller;
    const unsigned secondFlags = secondTarget->flags;
    secondTarget->secondBlendSpan = static_cast<float>(secondSpan);
    secondTarget->flags = secondFlags | 0x100u;
}
void CWorldAnimEntity::BindChannels(WorldEntityDefinition* description, volatile unsigned* words) {
    void* const part = reinterpret_cast<void*>(reinterpret_cast<unsigned>(&controller->poseSource));
    const unsigned skeletonHash = CodeAt<Hash>(0x00460bf0u)(reinterpret_cast<const char*>(NFS_AT(rdata_00893B48)));
    void* const skeleton = SkeletonRegistry::Find(skeletonHash);
    WorldEntityAnimation* const animation = description->animation;
    const unsigned animationFlags = animation->flags;
    words[0] = reinterpret_cast<unsigned>(skeleton);
    static_cast<CAnimPart*>(part)->Initialize(skeleton);
    CWorldAnimCtrl* const current = controller;
    const unsigned oldFlags = current->flags;
    current->flags = oldFlags | (animationFlags == 0 ? 0x28u : animationFlags);
    const unsigned texts[3] = {NFS_AT(rdata_008935A4), NFS_AT(rdata_008935A0), NFS_AT(rdata_0089359C)};
    for (unsigned index = 0; index != 3; ++index) {
        if ((description->channels & (1u << index)) != 0) {
            const unsigned seed = description->channelSeed;
            const unsigned hash = CodeAt<SeededHash>(0x00460c20u)(reinterpret_cast<const char*>(texts[index]), seed);
            controller->AcquireChannel(hash, index);
        }
    }
}
void CWorldAnimEntity::ConfigurePlayback(WorldEntityDefinition* description, volatile unsigned* words,
                                          CWorldAnimCtrl* current) {
    WorldEntityAnimation* const rangeRecord = description->animation;
    const unsigned char rangeFlags = *reinterpret_cast<const volatile unsigned char*>(&rangeRecord->flags);
    if ((rangeFlags & 0x40u) != 0) {
        const unsigned last = rangeRecord->lastFrame;
        const unsigned first = rangeRecord->firstFrame;
        current->flags = current->flags | 0x40u;
        current->firstFrame = first;
        current->lastFrame = last;
    }
    WorldEntityAnimation* const phaseRecord = description->animation;
    if ((phaseRecord->flags & 0x200u) != 0) {
        CWorldAnimCtrl* const phaseControl = controller;
        words[0] = 0x69babe69u;
        const long double length = phaseControl->length;
        const long double scaledLength = length * Constant(NFS_AT(sharedFloatOneThirtieth));
        const long double speed = phaseControl->speed;
        const long double duration = speed * phaseControl->frameRate;
        const long double range = scaledLength / duration * Constant(NFS_AT(sharedGeneralHalf));
        const volatile float roundedRange = static_cast<float>(range);
        const unsigned rangeWord = *reinterpret_cast<const volatile RawWord*>(&roundedRange);
        const long double phase = CodeAt<RandomWord>(0x0045d9e0u)(rangeWord, &words[0]);
        CWorldAnimCtrl* const target = controller;
        const unsigned oldFlags = target->flags;
        target->secondBlendSpan = static_cast<float>(phase);
        target->flags = oldFlags | 0x100u;
    }
    WorldEntityAnimation* const startRecord = description->animation;
    if ((startRecord->flags & 0x400u) != 0) {
        CWorldAnimCtrl* const startControl = controller;
        words[1] = 0x69babe69u;
        const unsigned length = startControl->lengthWord;
        words[0] = length;
        const long double start = CodeAt<RandomWord>(0x0045d9e0u)(length, &words[1]);
        FloatCell(words[0]) = static_cast<float>(start);
        const unsigned startWord = words[0];
        controller->SeekWord(startWord);
    }
    WorldEntityAnimation* const finalRecord = description->animation;
    if (finalRecord->firstOverride != 0 || finalRecord->secondOverride != 0) {
        CWorldAnimCtrl* const first = controller;
        first->flags = first->flags & ~8u;
        CWorldAnimCtrl* const second = controller;
        second->flags = second->flags | 0x810u;
    }
}
}  // namespace nfs::anim
