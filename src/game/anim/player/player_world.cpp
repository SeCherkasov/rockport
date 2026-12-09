#include "game/file/archives/resource_file.h"
#include "game/anim/resources/scene_resource_state.h"
#include "game/world/roads/trackstreamer.h"
#include "game/anim/channels/door_fade_channels.h"
#include "game/memory/runtime_memory.h"
#include "game/world/streaming/track_streamer_user_memory.h"
#include "game/anim/legacy/canimplayer.h"
#include "game/anim/resources/scene_sources.h"
#include "game/anim/world_scene/world_scene.h"
#include "game/anim/directory/directory.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::anim {
namespace {
using DeleteWorld = void* NFS_THISCALL(void*, unsigned);
using Count = int NFS_THISCALL(const void*, const void*);
using Free = void(void*);
template<class T> T volatile& Global(unsigned address) { return *reinterpret_cast<T volatile*>(address); }
struct __attribute__((may_alias)) WorldPrefix { void** volatile table; };
struct __attribute__((may_alias)) ResourcePrefix {
    unsigned char unknown00[0x3c];
    void* volatile buffer;
};
struct __attribute__((may_alias)) LoadedResource {
    LoadedResource* volatile next;
    LoadedResource* volatile previous;
    ResourcePrefix* volatile resource;
    unsigned unknown0c;
    int volatile storageKind;
};
static_assert(__builtin_offsetof(LoadedResource, resource) == 8);
static_assert(__builtin_offsetof(LoadedResource, storageKind) == 0x10);
static_assert(__builtin_offsetof(ResourcePrefix, buffer) == 0x3c);
struct WorldLifetime {
    CAnimPlayer* player;
    void* volatile allocation;
    volatile int stage;
};
void ReleaseUnpublishedWorld(void* payload) {
    auto& life = *static_cast<WorldLifetime*>(payload);
    if (life.stage >= 0) {
        life.stage = -1;
        ::nfs::memory::runtime::Release(life.allocation);
    }
}
void ConstructWorldScene(void* payload) {
    auto& life = *static_cast<WorldLifetime*>(payload);
    life.allocation = ::nfs::memory::runtime::Allocate(0x18u);
    life.stage = 0;
    void* const allocation = life.allocation;
    if (allocation != nullptr)
        life.player->typedWorldScene = static_cast<CAnimWorldScene*>(allocation)->Initialize();
    else
        life.player->worldScene = nullptr;
    life.stage = -1;
}
}  // namespace

void CAnimPlayer::InitializeWorldScene() {
    if (Global<unsigned char>(NFS_AT(data_0090D9EC)) != 0 ||
        Global<unsigned>(NFS_AT(bss_009260D8)) != 0) return;
    int count;
    if (Global<unsigned>(NFS_AT(bss_009260D8)) != 0 ||
        Global<unsigned>(NFS_AT(bss_009260D8)) != 0) count = -1;
    else count = CodeAt<Count>(0x0045d3a0u)(&WorldAnimInstanceDirectory::Shared().instances, nullptr);
    if (worldScene != nullptr || count <= 0) return;
    WorldLifetime life{this, nullptr, -1};
    platform::RunWithRuntimeCleanup(ConstructWorldScene, ReleaseUnpublishedWorld, &life);
}
void CAnimPlayer::Kill(unsigned release, unsigned keep) {
    const unsigned words[2] = {release, keep};
    KillArguments(words);
}
bool CAnimPlayer::PrepareKill() {
    if ((Global<unsigned char>(NFS_AT(data_0090D9EC)) != 0 ||
         Global<unsigned>(NFS_AT(bss_009260D8)) != 0) && worldScene == nullptr) return false;
    void* scene = worldScene;
    if (scene != nullptr) {
        static_cast<CAnimWorldScene*>(scene)->Clear();
        scene = worldScene;
        if (scene != nullptr) {
            void** const table = static_cast<WorldPrefix*>(scene)->table;
            auto* const destroy = *reinterpret_cast<DeleteWorld* volatile*>(table);
            destroy(scene, 1);
        }
        worldScene = nullptr;
    }
    return true;
}
void CAnimPlayer::KillArguments(const volatile unsigned* words) {
    if (!PrepareKill()) return;
    // Public value calls own these words; the physical entry tail-forwards its cells.
    const unsigned keep = words[1];
    const unsigned release = words[0];
    WorldAnimInstanceDirectory::Shared().Deinitialize(release, keep);
}
void CAnimPlayer::Update(float delta) {
    unsigned word;
    __builtin_memcpy(&word, &delta, sizeof word);
    UpdateArgument(word);
}
void CAnimPlayer::UpdateArgument(const volatile unsigned& delta) {
    void* const scene = worldScene;
    const unsigned captured = delta;
    // Both providers take the same saved raw float word; no FLD/FST copy.
    if (scene != nullptr) static_cast<CAnimWorldScene*>(scene)->UpdateTime(captured);
    DoorFadeChannels::Advance(captured);
}
bool CAnimPlayer::Unload(unsigned key) { return UnloadArgument(key); }
bool CAnimPlayer::UnloadArgument(const volatile unsigned& key) {
    const volatile auto& progress = SceneLoading();
    if (progress.active != 0) return false;
    const unsigned wanted = key;
    Global<unsigned char>(NFS_ADDR(::nfs::world::TrackStreamer::Current().field_2b1)) = 0;
    if (AnimationSceneSources::Find(wanted) == nullptr) return false;
    auto* const head = reinterpret_cast<LoadedResource*>(NFS_AT(data_0090DAE0));
    LoadedResource* node = head->next;
    while (node != head && node->resource == nullptr) node = node->next;
    if (node == head) return false;
    ::nfs::file::ResourceFile::Unload(
        reinterpret_cast<::nfs::file::ResourceFile*>(node->resource));
    const int kind = node->storageKind;
    if (kind == 1) {
        void* const buffer = node->resource->buffer;
        if (buffer != nullptr)
            ::nfs::world::ReleaseTrackUserMemory(&::nfs::world::TrackStreamer::Current(), buffer);
    } else if (kind == 2) {
        void* const buffer = node->resource->buffer;
        if (buffer != nullptr) CodeAt<Free>(0x004655f0u)(buffer);
    } else {
        CodeAt<Free>(0x004655f0u)(node->resource->buffer);
    }
    LoadedResource* const next = node->next;
    LoadedResource* const previous = node->previous;
    previous->next = next;
    next->previous = previous;
    ::nfs::memory::runtime::Release(node);
    return true;
}
}  // namespace nfs::anim
