#pragma once
#include <cstddef>

namespace nfs::anim {
struct SceneSourceEntries;
struct SceneSourceStateEntries;
struct __attribute__((may_alias)) AnimationSceneKey { unsigned volatile key; };
struct __attribute__((may_alias)) SceneSourceLink {
    void* volatile next;
    void* volatile previous;
};
struct __attribute__((may_alias)) AnimationScenePayload {
    unsigned volatile key;
    unsigned char unknown04[0x0c];
    AnimationSceneKey* volatile keyRecord;
    void* volatile data;
};
struct __attribute__((may_alias)) AnimationSceneSourceEntry {
    SceneSourceLink link;
    unsigned volatile key;
    void* volatile source;
    void* volatile extra;
};

// Only the 0x1c allocation made by AnimationSceneSources::Create is described.
// Other objects sharing this virtual table are outside this observed prefix.
struct __attribute__((may_alias)) AnimationSceneSource {
    void** volatile table;
    SceneSourceLink registryLink;
    void* volatile owner;
    AnimationScenePayload* volatile payload;
    SceneSourceLink entries;

    unsigned GetKey() const;
    void Destroy();
    AnimationSceneSource* Initialize(void* owner);
    AnimationSceneSourceEntry* Append(void* source, void* extra);

private:
    friend struct SceneSourceEntries;
    friend struct SceneSourceStateEntries;
    friend struct AnimationSceneSources;
    struct EntryRegisters { unsigned eax, ecx, edx; };
    void ReadKey(EntryRegisters& result) const;
    void DestroyEntries(EntryRegisters& result);
    AnimationSceneSource* InitializeArgument(const volatile unsigned& ownerWord);
    AnimationSceneSourceEntry* AppendArguments(const volatile unsigned* words);
};

struct AnimationSceneSources {
    static AnimationSceneSource* Find(unsigned key);
    static AnimationSceneSource* Create(void* owner, void* record);
    static int Load(void* chunk);
    static int Unload(void* chunk);

private:
    friend struct SceneSourceEntries;
    static AnimationSceneSource* FindArgument(const volatile unsigned& key);
    static AnimationSceneSource* CreateArguments(const volatile unsigned* words);
};
static_assert(sizeof(SceneSourceLink) == 8);
static_assert(offsetof(AnimationScenePayload, keyRecord) == 0x10);
static_assert(offsetof(AnimationScenePayload, data) == 0x14);
static_assert(sizeof(AnimationSceneSourceEntry) == 0x14);
static_assert(offsetof(AnimationSceneSourceEntry, key) == 8);
static_assert(offsetof(AnimationSceneSourceEntry, source) == 0xc);
static_assert(offsetof(AnimationSceneSourceEntry, extra) == 0x10);
static_assert(sizeof(AnimationSceneSource) == 0x1c);
static_assert(offsetof(AnimationSceneSource, registryLink) == 4);
static_assert(offsetof(AnimationSceneSource, owner) == 0xc);
static_assert(offsetof(AnimationSceneSource, payload) == 0x10);
static_assert(offsetof(AnimationSceneSource, entries) == 0x14);
}  // namespace nfs::anim
