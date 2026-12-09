#pragma once

#include "game/attrib/collections/collection_handle.h"

#include <cstddef>

namespace nfs::attrib { struct GameplayEntryReference; }

namespace nfs::race {

enum class GameplayObjectKind : unsigned {
    Activity = 0,
    Character = 1,
    Handler = 2,
    Marker = 3,
    State = 4,
    Trigger = 5,
};

// Common prefix of the objects registered by the gameplay vault loader.
// Derived activities, characters and markers append their own storage.
struct __attribute__((may_alias)) GameplayObject {
    unsigned vtable;
    attrib::CollectionHandle attributes;
    unsigned char flags;
    unsigned char unk_19;
    unsigned short referenceCount;
    attrib::GameplayEntryReference* references;
    GameplayObject* previous;
    GameplayObject* next;

    GameplayObject* Initialize(const unsigned* description, unsigned kind);
    GameplayObject* InitializeCopy(attrib::CollectionHandle* source, unsigned kind);
    void Destroy();
    static GameplayObject* NFS_THISCALL Delete(GameplayObject*, unsigned)
        __attribute__((naked, noipa));
    void Link(unsigned kind);
    void Unlink();
    GameplayObjectKind Kind();
    bool ReadPosition(void* output);
    bool ReadDirection(void* output);
    void MarkStreamUse(unsigned char mark);

private:
    struct Construction;
    void ResetHeader();
    void Link(unsigned kind, GameplayObject* head);
    static void ReleaseAttributes(void* payload);
    static void FinishConstruction(void* payload);
    static void DestroyObject(void* payload);
};
static_assert(offsetof(GameplayObject, attributes) == 4);
static_assert(offsetof(GameplayObject, flags) == 0x18);
static_assert(offsetof(GameplayObject, referenceCount) == 0x1a);
static_assert(offsetof(GameplayObject, references) == 0x1c);
static_assert(offsetof(GameplayObject, previous) == 0x20);
static_assert(offsetof(GameplayObject, next) == 0x24);
static_assert(sizeof(GameplayObject) == 0x28);

// Numeric kinds remain open: several providers use kinds with unknown names.
class GameplayObjectRegistry {
public:
    static GameplayObject* ActivityHead() { return ReadHead(kActivity); }
    static GameplayObject* HandlerHead() { return ReadHead(kHandler); }
    static GameplayObject* ActivityRecordHead() { return ReadHead(kActivityRecord); }
    static GameplayObject* MarkerHead() { return ReadHead(kMarker); }

    static GameplayObject* FindActivity(unsigned collectionKey);
    static GameplayObject* FindCharacter(unsigned collectionKey);
    static GameplayObject* FindRoute(unsigned collectionKey);
    static GameplayObject* FindMarker(unsigned collectionKey);

private:
    friend struct GameplayObject;
    static constexpr unsigned kActivity = 0;
    static constexpr unsigned kCharacter = 1;
    static constexpr unsigned kHandler = 2;
    static constexpr unsigned kRoute = 3;
    static constexpr unsigned kActivityRecord = 4;
    static constexpr unsigned kMarker = 5;
    static constexpr unsigned kHeadCount = 6;

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    static GameplayObject* heads_[kHeadCount];
#endif
    static GameplayObject*& Head(unsigned kind) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return heads_[kind];
#else
        return reinterpret_cast<GameplayObject**>(0x0091dfe4u)[kind];
#endif
    }
    static GameplayObject* ReadHead(unsigned kind) {
        return static_cast<GameplayObject* volatile&>(Head(kind));
    }
    static GameplayObject* Find(unsigned kind, unsigned collectionKey);
};

}  // namespace nfs::race
