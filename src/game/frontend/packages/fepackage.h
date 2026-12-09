#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::frontend {

struct FEPackageData;
struct FEObject;
enum class FEObjectKind : unsigned { Image = 1, Text = 2, Group = 5 };
struct FEngine;
struct FEScript;
struct ScriptEventPacket;
struct PackageObjectPacket;
struct PackageGuidQueryFrame;
struct PackageObjectInitializationFrame;
struct PackageAttachmentPacket;

struct PackageList {
    static void* NFS_THISCALL InsertAfter(PackageList* self, void* node,
                                        void* position);
    static void* NFS_THISCALL PushFront(PackageList* self, void* node);
    static void NFS_THISCALL ReplaceNodeReference(PackageList* self,
                                                void* previous,
                                                void* replacement);

    unsigned table;
    unsigned count;
    void* head;
    void* tail;
};
static_assert(offsetof(PackageList, count) == 4);
static_assert(offsetof(PackageList, head) == 8);
static_assert(offsetof(PackageList, tail) == 0xc);
static_assert(sizeof(PackageList) == 0x10);

struct PackageMouseState {
    union {
        unsigned unk_00;
        void* element;
    };
    union {
        unsigned unk_04;
        float acrossOffset;
    };
    union {
        unsigned unk_08;
        float downOffset;
    };
    union {
        unsigned unk_0c;
        unsigned state;
    };
};
static_assert(offsetof(PackageMouseState, element) == 0);
static_assert(offsetof(PackageMouseState, acrossOffset) == 4);
static_assert(offsetof(PackageMouseState, downOffset) == 8);
static_assert(offsetof(PackageMouseState, state) == 0xc);
static_assert(sizeof(PackageMouseState) == 0x10);

// Package storage is allocated as 0xb8 bytes by the package reader.
struct FEPackage {
    static void NFS_THISCALL IssueScriptEvents(
        FEPackage* self, FEngine* engine, FEObject* object, FEScript* script,
        unsigned first, unsigned last);
    void IssueScriptEventsBorrowed(ScriptEventPacket& packet);

    union {
        unsigned table;
        unsigned unk_00;
    };
    FEPackage* next;
    FEPackage* previous;
    const char* name;
    unsigned nameHash;
    unsigned char field_14;
    unsigned char flag_15;
    unsigned char field_16;
    unsigned char field_17;
    unsigned char field_18;
    unsigned char unk_19[3];
    int sortKey;
    union {
        unsigned unk_20;
        unsigned messageMask;
    };
    union {
        unsigned unk_24;
        unsigned savedMessageMask;
    };
    unsigned char unk_28;
    unsigned char unk_29[7];
    union {
        void* field_30;
        FEngine* engine;
    };
    int field_34;
    void* field_38;
    FEPackage* parent;
    FEPackageData* data;
    union {
        PackageList objects;
        struct {
            unsigned field_44;
            unsigned field_48;
            void* field_4c;
            void* field_50;
        };
    };
    union {
        PackageList list_54;
        struct {
            unsigned field_54;
            unsigned field_58;
            void* field_5c;
            void* field_60;
        };
    };
    unsigned field_64;
    unsigned field_68;
    unsigned field_6c;
    void* field_70;
    union {
        PackageList list_74;
        struct {
            unsigned field_74;
            unsigned field_78;
            void* field_7c;
            void* field_80;
        };
    };
    unsigned field_84;
    void* field_88;
    union {
        void* field_8c;
        FEObject* attachedObject;
    };
    void* field_90;
    unsigned field_94;
    void* field_98;
    union {
        PackageList list_9c;
        struct {
            unsigned field_9c;
            unsigned field_a0;
            void* field_a4;
            void* field_a8;
        };
    };
    PackageMouseState* mouseStates;
    unsigned field_b0;
    unsigned field_b4;

    static void NFS_THISCALL AdvanceFrame(FEPackage* package, void* engine, int elapsed);

    static void NFS_THISCALL AdvanceObject(FEPackage* package, FEObject* object, int elapsed);
    static void NFS_THISCALL AdvanceGroup(FEPackage* package, FEObject* group, int elapsed);
    void AdvanceObjectBorrowed(PackageObjectPacket& packet);
    void AdvanceGroupBorrowed(PackageObjectPacket& packet);

    static void* NFS_THISCALL AppendSeparateMessage(FEPackage* self, void* message);

    void Initialize();
    static void NFS_THISCALL Destroy(FEPackage*);
    static FEPackage* NFS_THISCALL DeleteEntry(FEPackage*, unsigned flags);
    bool Startup(void* reader);
    void ConnectObjectResources();
    void BuildMouseStates();
    static unsigned NFS_THISCALL __attribute__((naked, noipa)) InitializeObjectStates(
        FEPackage* self);
    unsigned InitializeObjectStatesBorrowed(PackageObjectInitializationFrame& frame);

    // Native entries retain their actual argument and visitor homes.
    static void* NFS_THISCALL __attribute__((naked, noipa)) AdoptObject(
        FEPackage* self, FEObject* object);
    static FEObject* NFS_THISCALL __attribute__((naked, noipa)) FindObjectByGuid(
        FEPackage* self, unsigned guid);
    FEObject* FindObjectByHash(unsigned hash);
    static FEObject* FindCurrentObjectByHash(const char* packageName, unsigned hash);
    static FEObject* FindCurrentObjectByHash(const char* packageName, unsigned hash, FEObjectKind kind);
    static void SelectCurrentObjectScript(const char* packageName, unsigned objectHash,
                                          unsigned scriptHash, unsigned char resetTime);
    FEObject* FindObjectByGuidBorrowed(PackageGuidQueryFrame& frame);

    static unsigned NFS_THISCALL __attribute__((naked, noipa)) SetAttachedObject(
        FEPackage* self, FEObject* object, unsigned char announce);
    unsigned AnnounceAttachmentDepartureBorrowed(volatile PackageAttachmentPacket& packet);
    unsigned PublishAttachmentBorrowed(FEObject* heldObject, unsigned departureReply,
                                        volatile PackageAttachmentPacket& packet);

    void* RenderInfo();
    unsigned char VisitChildren(void* object, void* visitor);
    unsigned char VisitObjects(void* visitor);
    void VisitRenderBindings();

private:
    void AdvanceObjects(void* first, int heldElapsed);
    void VisitPendingObjects();
};

static_assert(offsetof(FEPackage, table) == 0);
static_assert(offsetof(FEPackage, next) == 4);
static_assert(offsetof(FEPackage, previous) == 8);
static_assert(offsetof(FEPackage, name) == 0xc);
static_assert(offsetof(FEPackage, nameHash) == 0x10);
static_assert(offsetof(FEPackage, field_14) == 0x14);
static_assert(offsetof(FEPackage, flag_15) == 0x15);
static_assert(offsetof(FEPackage, sortKey) == 0x1c);
static_assert(offsetof(FEPackage, unk_20) == 0x20);
static_assert(offsetof(FEPackage, unk_28) == 0x28);
static_assert(offsetof(FEPackage, field_30) == 0x30);
static_assert(offsetof(FEPackage, engine) == 0x30);
static_assert(offsetof(FEPackage, field_34) == 0x34);
static_assert(offsetof(FEPackage, parent) == 0x3c);
static_assert(offsetof(FEPackage, messageMask) == 0x20);
static_assert(offsetof(FEPackage, savedMessageMask) == 0x24);
static_assert(offsetof(FEPackage, field_5c) == 0x5c);
static_assert(offsetof(FEPackage, field_6c) == 0x6c);
static_assert(offsetof(FEPackage, field_70) == 0x70);
static_assert(offsetof(FEPackage, field_7c) == 0x7c);
static_assert(offsetof(FEPackage, data) == 0x40);
static_assert(offsetof(FEPackage, field_4c) == 0x4c);
static_assert(offsetof(FEPackage, field_64) == 0x64);
static_assert(offsetof(FEPackage, field_68) == 0x68);
static_assert(offsetof(FEPackage, field_8c) == 0x8c);
static_assert(offsetof(FEPackage, attachedObject) == 0x8c);
static_assert(offsetof(FEPackage, field_b4) == 0xb4);
static_assert(offsetof(FEPackage, field_38) == 0x38);
static_assert(offsetof(FEPackage, objects) == 0x44);
static_assert(offsetof(FEPackage, list_54) == 0x54);
static_assert(offsetof(FEPackage, list_74) == 0x74);
static_assert(offsetof(FEPackage, field_88) == 0x88);
static_assert(offsetof(FEPackage, field_90) == 0x90);
static_assert(offsetof(FEPackage, field_98) == 0x98);
static_assert(offsetof(FEPackage, list_9c) == 0x9c);
static_assert(offsetof(FEPackage, mouseStates) == 0xac);
static_assert(offsetof(FEPackage, field_b0) == 0xb0);
static_assert(sizeof(FEPackage) == 0xb8);

}  // namespace nfs::frontend
