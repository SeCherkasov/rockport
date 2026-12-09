#pragma once

#include "game/race/objects/gameplay_object.h"
#include "game/stl/legacy/nodetraits.h"

#include <cstddef>

namespace nfs::race {

struct GameplayObjectCursor;

// An activity owns its registered object prefix and vector-valued handler tree.
struct __attribute__((may_alias)) GameplayActivity {
    using HandlerTree = stl::Tree<stl::Node24Vector::Value>;

    GameplayObject object;
    unsigned dispatchKey;
    unsigned activeHandlerKey;
    HandlerTree handlerGroups;
    unsigned char running;
    unsigned char luaRegistered;
    unsigned char unk_3e[2];

    GameplayActivity* Initialize(const unsigned* description);
    GameplayActivity* InitializeCopy(attrib::CollectionHandle* source);
    void Activate();
    void Destroy();
    void Flush();
    void Attach(unsigned key);
    void BuildRecordTree();
    void* FindRecordByName(const char* name);
    void EnsureRegistryTable(void* lua);
    void Suspend();
    static void FlushMarkedActivities();
    static unsigned NFS_STDCALL StartMarkedActivities(unsigned allowGated)
        __attribute__((naked, noipa));
    void Start();
    void Shutdown();
    int BuildActivityTables(void* lua);
    void HandleMessage(void* message);
    void PostMessage(unsigned kind);
    void ChangeRecord(GameplayObject* record);

private:
    static unsigned StartMarkedActivitiesBorrowed(volatile unsigned* arguments,
        GameplayObjectCursor* cursor, unsigned incoming)
        __attribute__((noipa, force_align_arg_pointer));
    struct Lifetime {
        GameplayActivity* activity;
        volatile int stage;
    };
    static void ConstructMembers(void* payload);
    static void DestroyMembers(void* payload);
    static void ReleaseNextMember(void* payload);
    static void UnwindMembers(void* payload);
    void ClearHandlerGroups();
    void ReleaseHandlerGroups();
};

static_assert(offsetof(GameplayActivity, object) == 0);
static_assert(offsetof(GameplayActivity, object) + offsetof(GameplayObject, attributes) == 4);
static_assert(offsetof(GameplayActivity, dispatchKey) == 0x28);
static_assert(offsetof(GameplayActivity, activeHandlerKey) == 0x2c);
static_assert(offsetof(GameplayActivity, handlerGroups) == 0x30);
static_assert(offsetof(GameplayActivity, running) == 0x3c);
static_assert(offsetof(GameplayActivity, luaRegistered) == 0x3d);
static_assert(sizeof(GameplayActivity) == 0x40);

}  // namespace nfs::race
