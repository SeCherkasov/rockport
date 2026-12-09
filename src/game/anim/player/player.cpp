#include "game/anim/legacy/canimplayer.h"
#include "game/anim/resources/scene_sources.h"
#include "game/anim/legacy/canimscene.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/anim/original_data/objects.h"

namespace nfs::str { unsigned Hash(const char*); }
namespace nfs::anim {
namespace {
typedef float AliasedFloat __attribute__((may_alias));
using ReadTime = long double NFS_THISCALL(void*);
using ReadFlag = unsigned char NFS_THISCALL(void*);
using SetWord = void NFS_THISCALL(void*, unsigned);
using DeleteScene = void* NFS_THISCALL(void*, unsigned);
struct __attribute__((may_alias)) SceneLink {
    void* volatile next;
    void* volatile previous;
};
struct __attribute__((may_alias)) ScenePrefix {
    void** volatile table;
    SceneLink link;
    unsigned volatile ticket;
};
ScenePrefix* SceneFromLink(void* link) {
    const unsigned word = reinterpret_cast<unsigned>(link);
    return reinterpret_cast<ScenePrefix*>(word != 0 ? word - 4u : 0u);
}
template<class Fn> Fn* Slot(ScenePrefix* scene, unsigned offset) {
    void** const table = scene->table;
    return *reinterpret_cast<Fn* volatile*>(reinterpret_cast<unsigned>(table) + offset);
}
struct RingLifetime { CAnimPlayer* player; volatile int stage; };
void ReleaseRing(void* payload) {
    auto& life = *static_cast<RingLifetime*>(payload);
    if (life.stage >= 0) {
        life.stage = -1;
        life.player->scenes.Drain();
    }
}
void InitializePlayer(void* payload) {
    auto& life = *static_cast<RingLifetime*>(payload);
    CAnimPlayer& player = *life.player;
    void* const head = reinterpret_cast<void*>(reinterpret_cast<unsigned>(&player) + 4u);
    player.table = reinterpret_cast<void**>(NFS_AT(rdata_0089388C, __builtin_offsetof(copy::Rdata_0089388C, field_10)));
    player.firstSceneLink = head;
    player.lastSceneLink = head;
    life.stage = 0;
    *reinterpret_cast<volatile unsigned*>(NFS_AT(data_0090DA0C)) =
        Named<unsigned(const char*)>(&str::Hash)(reinterpret_cast<const char*>(NFS_AT(rdata_0089388C)));
    player.worldScene = nullptr;
    life.stage = -1;
}
}  // namespace

CAnimPlayer* CAnimPlayer::Initialize() {
    RingLifetime life{this, -1};
    platform::RunWithRuntimeCleanup(InitializePlayer, ReleaseRing, &life);
    return this;
}
CAnimScene* CAnimPlayer::FindAnimScene(unsigned key) { return FindSceneArgument(key); }
CAnimScene* CAnimPlayer::FindSceneArgument(const volatile unsigned& key) {
    ScenePrefix* node = SceneFromLink(firstSceneLink);
    const unsigned wanted = key;
    ScenePrefix* const sentinel = SceneFromLink(reinterpret_cast<void*>(reinterpret_cast<unsigned>(this) + 4u));
    while (node != sentinel) {
        if (node->ticket == wanted) return reinterpret_cast<CAnimScene*>(node);
        node = SceneFromLink(node->link.next);
    }
    return nullptr;
}
void* CAnimPlayer::GetWorldAnimScene() const { return worldScene; }
bool CAnimPlayer::AnyPlaying() {
    ScenePrefix* node = SceneFromLink(firstSceneLink);
    ScenePrefix* const sentinel = SceneFromLink(reinterpret_cast<void*>(reinterpret_cast<unsigned>(this) + 4u));
    while (node != sentinel) {
        if (Slot<ReadFlag>(node, 8)(node) != 0) return true;
        node = SceneFromLink(node->link.next);
    }
    return false;
}
int CAnimPlayer::InProgress(unsigned key) { return InProgressArgument(key); }
int CAnimPlayer::InProgressArgument(volatile unsigned& key) {
    CAnimScene* const found = FindAnimScene(key);
    if (found == nullptr) return 0;
    auto* const scene = reinterpret_cast<ScenePrefix*>(found);
    const long double length = Slot<ReadTime>(scene, 0x28)(scene);
    *reinterpret_cast<volatile AliasedFloat*>(&key) = static_cast<float>(length);
    const long double time = Slot<ReadTime>(scene, 0x24)(scene);
    return time < *reinterpret_cast<volatile float*>(&key) ? 1 : 0;
}
bool CAnimPlayer::ApplyToScene(unsigned key, unsigned value) {
    const unsigned words[2] = {key, value};
    return ApplyArguments(words);
}
bool CAnimPlayer::ApplyArguments(const volatile unsigned* words) {
    CAnimScene* const scene = FindAnimScene(words[0]);
    if (scene == nullptr) return false;
    const unsigned value = words[1];
    Slot<SetWord>(reinterpret_cast<ScenePrefix*>(scene), 0x10)(scene, value);
    return true;
}
void CAnimPlayer::DestroyScene(unsigned key) {
    CAnimScene* const scene = FindAnimScene(key);
    if (scene == nullptr) return;
    scene->Unload();
    auto* const node = reinterpret_cast<ScenePrefix*>(scene);
    auto* const previous = static_cast<SceneLink*>(node->link.previous);
    auto* const next = static_cast<SceneLink*>(node->link.next);
    previous->next = next;
    next->previous = previous;
    Slot<DeleteScene>(node, 0x34)(scene, 1);
}
bool CAnimPlayer::Play(unsigned key) {
    CAnimScene* const scene = FindAnimScene(key);
    if (scene == nullptr) return false;
    const int state = scene->playbackState;
    if (state == 0) {
        const unsigned value = scene->startTimeWord;
        Slot<SetWord>(reinterpret_cast<ScenePrefix*>(scene), 0x10)(scene, value);
        scene->BindToGame();
        scene->playbackState = 2;
    } else if (state == 1) {
        scene->playbackState = 2;
    }
    return true;
}
bool CAnimPlayer::Stop(unsigned key, unsigned notify) {
    const unsigned words[2] = {key, notify};
    return StopArguments(words);
}
bool CAnimPlayer::StopArguments(const volatile unsigned* words) {
    const unsigned key = words[0];
    CAnimScene* const scene = FindAnimScene(key);
    if (scene == nullptr) return false;
    const bool retiring = scene->Stop();
    if (retiring && *reinterpret_cast<const volatile unsigned char*>(words + 1) != 0)
        DestroyScene(key);
    return retiring;
}
unsigned CAnimPlayer::CreateByKey(unsigned key, unsigned flags, unsigned first, unsigned second) {
    const unsigned words[4] = {key, flags, first, second};
    return CreateArguments(words, false);
}
unsigned CAnimPlayer::CreateAndPlay(unsigned key, unsigned flags, unsigned first, unsigned second) {
    const unsigned words[4] = {key, flags, first, second};
    return CreateArguments(words, true);
}
unsigned CAnimPlayer::CreateArguments(const volatile unsigned* words, bool play) {
    void* const source = AnimationSceneSources::Find(words[0]);
    if (source == nullptr) return 0;
    const unsigned second = words[3];
    const unsigned first = words[2];
    const unsigned flags = words[1];
    const unsigned ticket = CAnimScene::CreateFor(*this, source, flags, first, second);
    if (play && ticket != 0) Play(ticket);
    return ticket;
}
}  // namespace nfs::anim
