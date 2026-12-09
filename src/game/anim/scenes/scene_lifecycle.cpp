#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/world/spatial/spacenode.h"
#include "game/memory/runtime_memory.h"
#include "game/world/legacy/visiblesectionmanager.h"
#include "game/memory/pools/pooled_list_nodes.h"
#include "game/containers/intrusive_list_disposal.h"
#include "game/anim/legacy/canimscene.h"
#include "game/anim/world_scene/animation_origin.h"

#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render { void* GetTextureInfo_503400(unsigned, int, int); }
namespace nfs::str { unsigned Hash(const char*); }
namespace nfs::sweep06 { void Shuffle_45ecf0(void*, void*, void*); }
namespace nfs::anim {
namespace {
struct __attribute__((may_alias)) SceneDefinition {
    unsigned char unknown00[0x18];
    int volatile mode;
    unsigned unknown1c[3];
    int volatile firstFrame;
    int volatile lastFrame;
    char name[1];
};
struct __attribute__((may_alias)) SceneRecord {
    unsigned char unknown00[0x10];
    SceneDefinition* volatile definition;
};
struct __attribute__((may_alias)) SceneSpaceNode {
    unsigned char unknown00[0x60];
    math::Matrix4 transform;
    unsigned char unknowna0[0x54];
    unsigned volatile dirty;
};
struct __attribute__((may_alias)) EntityTable {
    using Delete = void NFS_THISCALL(void*, unsigned);
    Delete* volatile destroy;
    unsigned unknown04;
    using Clear = void NFS_THISCALL(void*);
    Clear* volatile clear;
    unsigned unknown0c[4];
    using Render = void NFS_THISCALL(void*, unsigned, unsigned);
    Render* volatile render;
};
struct __attribute__((may_alias)) SceneEntity { const EntityTable* volatile table; };
struct __attribute__((may_alias)) SceneTable {
    unsigned unknown00[2];
    using Query = unsigned char NFS_THISCALL(void*);
    Query* volatile query;
    unsigned unknown0c;
    using SetPosition = void NFS_THISCALL(void*, unsigned);
    SetPosition* volatile setPosition;
};
static_assert(offsetof(SceneDefinition, firstFrame) == 0x28);
static_assert(offsetof(SceneDefinition, name) == 0x30);
static_assert(offsetof(SceneSpaceNode, dirty) == 0xf4);
static_assert(offsetof(EntityTable, render) == 0x1c);
static_assert(offsetof(SceneTable, setPosition) == 0x10);
using Self = void NFS_THISCALL(void*);
using Multiply = void(void*, void*, void*);
using Hash = unsigned(const char*);
using Texture = void*(unsigned, int, int);

SceneEntityLink* EntityHead(CAnimScene* scene) {
    return reinterpret_cast<SceneEntityLink*>(reinterpret_cast<unsigned>(scene) + 0x14u);
}
void ReleaseNode(SceneEntityLink* node) {
    SceneEntityLink* const next = node->next;
    SceneEntityLink* const previous = node->previous;
    previous->next = next;
    next->previous = previous;
    ::nfs::memory::PooledListNodes::Release(node);
}
void DrainEntities(CAnimScene* scene, SceneEntityLink* node) {
    SceneEntityLink* const head = EntityHead(scene);
    while (node != head) {
        ReleaseNode(node);
        node = scene->firstEntity;
    }
}
struct SceneLifetime {
    CAnimScene* scene;
    int volatile stage;
};
void ReleaseEntityRing(void* payload) {
    auto& lifetime = *static_cast<SceneLifetime*>(payload);
    if (lifetime.stage >= 0) {
        lifetime.stage = -1;
        DrainEntities(lifetime.scene, lifetime.scene->firstEntity);
    }
}
void DestroyStorage(void* payload) {
    auto& lifetime = *static_cast<SceneLifetime*>(payload);
    CAnimScene* const scene = lifetime.scene;
    scene->table = reinterpret_cast<void**>(NFS_AT(rdata_00893AF4, 4));
    lifetime.stage = 0;
    reinterpret_cast<containers::IntrusiveObjectList*>(
        const_cast<void**>(&scene->propertyFirst))->Clear();
    SceneEntityLink* const first = scene->firstEntity;
    lifetime.stage = -1;
    DrainEntities(scene, first);
}
float FrameScale() { return *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatOneThirtieth)); }
}  // namespace

void CAnimScene::Initialize(void* source, unsigned flags, unsigned first, unsigned second) {
    const unsigned words[4] = {reinterpret_cast<unsigned>(source), flags, first, second};
    InitializeArguments(words);
}
void CAnimScene::InitializeArguments(const volatile unsigned* words) {
    record = reinterpret_cast<void*>(words[0]);
    table = reinterpret_cast<void**>(NFS_AT(rdata_00893AF4, 4));
    ticket = 0;
    SceneEntityLink* const head = EntityHead(this);
    firstEntity = head;
    lastEntity = head;
    playbackState = 0;
    elapsedTimeWord = 0;
    previousStepWord = 0;
    startTimeWord = 0;
    endTimeWord = 0;
    void* const propertyHead = reinterpret_cast<void*>(reinterpret_cast<unsigned>(&propertyFirst));
    propertyFirst = propertyHead;
    propertyLast = propertyHead;
    configuration = words[1];
    firstArgument = words[2];
    secondArgument = words[3];
    bound = 0;
    pendingStart = 0;
    spaceNode = nullptr;
    unsigned next = *reinterpret_cast<volatile unsigned*>(NFS_AT(data_0090DA7C)) + 1u;
    *reinterpret_cast<volatile unsigned*>(NFS_AT(data_0090DA7C)) = next;
    if (static_cast<int>(next) >= 0x10000) {
        next = 1;
        *reinterpret_cast<volatile unsigned*>(NFS_AT(data_0090DA7C)) = next;
    }
    ticket = next;
    // The first identity publishes zero words before its four diagonal words.
    static constexpr unsigned zeroIndices[] = {1, 2, 3, 4, 6, 7, 8, 9, 11, 12, 13, 14};
    for (unsigned i : zeroIndices)
        initialMatrixWords[i] = 0;
    initialMatrixWords[0] = 0x3f800000u;
    initialMatrixWords[5] = 0x3f800000u;
    initialMatrixWords[10] = 0x3f800000u;
    initialMatrixWords[15] = 0x3f800000u;
    for (unsigned i = 0; i != 16; ++i) offsetMatrixWords[i] = i % 5 == 0 ? 0x3f800000u : 0;
    for (unsigned i = 0; i != 16; ++i) combinedMatrixWords[i] = i % 5 == 0 ? 0x3f800000u : 0;
}
void CAnimScene::RenderEffects(unsigned view, unsigned flags) {
    RenderEffectsArguments(view, flags);
}
void CAnimScene::RenderEffectsArguments(const volatile unsigned& viewWord,
                                       const volatile unsigned& flagsWord) {
    SceneEntityLink* node = lastEntity;
    SceneEntityLink* const head = EntityHead(this);
    if (node == head) return;
    const unsigned flags = flagsWord;
    const unsigned view = viewWord;
    do {
        auto* const entity = static_cast<SceneEntity*>(node->entity);
        entity->table->render(entity, view, flags);
        node = node->previous;
    } while (node != head);
}
void CAnimScene::ClearAnimEntities() {
    SceneEntityLink* node = lastEntity;
    SceneEntityLink* const head = EntityHead(this);
    while (node != head) {
        auto* const entity = static_cast<SceneEntity*>(node->entity);
        entity->table->clear(entity);
        entity->table->destroy(entity, 1u);
        node = node->previous;
    }
    while (firstEntity != head) ReleaseNode(lastEntity);
}
bool CAnimScene::UnBind() {
    if (bound != 0) {
        auto* const ownTable = reinterpret_cast<const SceneTable*>(table);
        if (ownTable->query(this) != 0) pendingStart = 0;
        UnbindCars();
        bound = 0;
    }
    return true;
}
bool CAnimScene::Stop() {
    const int state = playbackState;
    if (state == 1 || state == 2) {
        playbackState = 0;
        UnBind();
        const unsigned start = startTimeWord;
        auto* const ownTable = reinterpret_cast<const SceneTable*>(table);
        ownTable->setPosition(this, start);
    }
    return true;
}
bool CAnimScene::Configure() {
    auto* const source = static_cast<SceneRecord*>(record);
    SceneDefinition* const description = source->definition;
    *reinterpret_cast<volatile unsigned char*>(NFS_AT(data_0090DA74)) = description->mode == 0;
    const int mode = description->mode;
    const unsigned char active = mode == 0 || mode == 3 || mode == 2;
    alignas(16) math::Matrix4 spin, shift, product;
    AnimationOrigin::GetInitialMatrices(&spin.rows[0][0], &shift.rows[0][0], active);
    spin.CopyTo(initialMatrix);
    shift.CopyTo(offsetMatrix);
    Named<Multiply>(&sweep06::Shuffle_45ecf0)(&product, &shift, &spin);
    product.CopyTo(combinedMatrix);
    auto* const node = reinterpret_cast<SceneSpaceNode*>(world::SpaceNode::Create(nullptr));
    spaceNode = node;
    product.CopyTo(node->transform);
    if (node->dirty == 0) ::nfs::world::SpaceNode::MarkSubtreeDirty(reinterpret_cast<::nfs::world::SpaceNode*>(node));
    ClearCarControllers();
    SetCarAnimationPositions();
    CreateCarAnimationControllers();
    CreateAnimEntities();
    const int settled = description->mode;
    if (settled == 0 || settled == 3) {
        FindOrAddProperty(nullptr, 1);
        FindOrAddProperty(reinterpret_cast<void*>(2u), 1);
    }
    if (bound == 0) {
        auto* const freshSource = static_cast<SceneRecord*>(record);
        pendingStart = 1;
        SceneDefinition* const fresh = freshSource->definition;
        const long double first = fresh->firstFrame;
        startTime = static_cast<float>(first * FrameScale());
        const long double last = fresh->lastFrame;
        endTime = static_cast<float>(last * FrameScale());
        BindCars();
        bound = 1;
    }
    ResetCarSlots();
    const unsigned hash = Named<Hash>(&str::Hash)(reinterpret_cast<const char*>(NFS_AT(rdata_00893508)));
    *reinterpret_cast<void* volatile*>(NFS_AT(data_0090D9E8)) = Named<Texture>(&render::GetTextureInfo_503400)(hash, 1, 0);
    auto* const namedSource = static_cast<SceneRecord*>(record);
    char* const name = namedSource->definition->name;
    if (*reinterpret_cast<volatile char*>(name) != 0)
        ::nfs::world::VisibleSectionManager::Shared().SelectOverlay(name);
    return true;
}
void CAnimScene::Destroy() {
    SceneLifetime lifetime{this, -1};
    platform::RunWithRuntimeCleanup(DestroyStorage, ReleaseEntityRing, &lifetime);
}
CAnimScene* CAnimScene::DeleteArgument(const volatile unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0)
        ::nfs::memory::runtime::Release(this);
    return this;
}
unsigned CAnimScene::CreateFor(CAnimPlayer& player, void* source, unsigned flags,
                               unsigned first, unsigned second) {
    const unsigned words[4] = {reinterpret_cast<unsigned>(source), flags, first, second};
    return CreateArguments(player, words);
}
unsigned CAnimScene::CreateArguments(CAnimPlayer& player, const volatile unsigned* words) {
    auto* const scene = static_cast<CAnimScene*>(::nfs::memory::runtime::Allocate(0x120u));
    if (scene != nullptr) {
        const unsigned fourth = words[3];
        const unsigned third = words[2];
        const unsigned second = words[1];
        const unsigned first = words[0];
        const unsigned copied[4] = {first, second, third, fourth};
        scene->InitializeArguments(copied);
    }
    // Allocation failure still enters Configure with a null receiver in native.
    if (!scene->Configure()) return 0;
    void* const link = scene != nullptr ? reinterpret_cast<void*>(reinterpret_cast<unsigned>(scene) + 4u) : nullptr;
    auto* const tail = reinterpret_cast<void* volatile*>(player.lastSceneLink);
    void* const head = reinterpret_cast<void*>(reinterpret_cast<unsigned>(&player) + 4u);
    tail[0] = link;
    player.lastSceneLink = link;
    auto* const node = static_cast<void* volatile*>(link);
    node[1] = reinterpret_cast<void*>(reinterpret_cast<unsigned>(tail));
    node[0] = head;
    return scene->ticket;
}
}  // namespace nfs::anim
