#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/packages/fepackagelist.h"
#include "game/frontend/input/pointer_sample_state.h"

namespace nfs::frontend {

struct PackagePointerPacket;

// Library-package prefix observed by FEngine; allocation and destruction are external.
struct FELibraryPackage {
    unsigned table;
    FELibraryPackage* next;
    FELibraryPackage* previous;
    unsigned char unk_0c[0x10];
    int references;
    unsigned char unk_20[0x18];
    void* nameStorage;
    unsigned char unk_3c[0x28];
    unsigned field_64;
    unsigned field_68;
};

struct FEngineMessage {
    unsigned table;
    FEngineMessage* next;
    FEngineMessage* previous;
    void* name;
    unsigned command;
    FEPackage* subject;
    void* key;
    void* extra;
};

struct FEnginePackageCommand {
    unsigned table;
    FEnginePackageCommand* next;
    FEnginePackageCommand* previous;
    const char* name;
    unsigned unk_10;
    unsigned flags;
    unsigned mask;
    FEPackage* subject;
};

template <class Node>
struct FEngineList {
    unsigned unk_00;
    unsigned count;
    Node* head;
    Node* tail;
};

// Engine storage is allocated as 0x5250 bytes. Compatibility views retain
// the observed fields used by clients outside the package and lifecycle owners.
struct FEngine {
    unsigned char field_0;
    unsigned char field_1;
    unsigned char field_2;
    unsigned char field_3;
    void* field_4;
    union {
        PointerSampleState pointerSample;
        struct {
            int field_8;
            int field_c;
            unsigned field_10;
            unsigned short field_14;
            unsigned short field_16;
            unsigned field_18;
            unsigned field_1c;
            unsigned field_20;
            unsigned char field_24;
            unsigned char field_25;
            unsigned char unk_26[2];
        };
    };
    unsigned field_28;
    unsigned field_2c;
    unsigned field_30;
    union {
        struct {
            unsigned field_34;
            unsigned char pad_38[0x48];
        };
        unsigned repeatDebits[19];
    };
    unsigned unk_80[0x13];
    unsigned field_cc;
    unsigned field_d0;
    unsigned short field_d4;
    unsigned char pad_d6[2];
    union {
        FEPackageList activePackages;
        struct {
            unsigned unk_d8;
            int field_dc;
            void* field_e0;
            void* field_e4;
        };
    };
    union {
        FEPackageList idlePackages;
        struct {
            unsigned unk_e8;
            unsigned unk_ec;
            void* field_f0;
            unsigned unk_f4;
        };
    };
    union {
        FEngineList<FELibraryPackage> libraryPackages;
        struct {
            unsigned unk_f8;
            unsigned unk_fc;
            void* field_100;
            unsigned unk_104;
        };
    };
    void* field_108;
    unsigned field_10c;
    unsigned char field_110;
    unsigned char pad_111[0x3fff];
    union {
        FEngineList<FEngineMessage> messages;
        struct {
            unsigned char field_4110;
            unsigned char pad_4111[0xb];
            void* field_411c;
        };
    };
    union {
        FEngineList<FEnginePackageCommand> packageCommands;
        struct {
            unsigned unk_4120;
            unsigned field_4124;
            unsigned unk_4128;
            unsigned unk_412c;
        };
    };
    FEngineList<void> widgetRegistry;
    unsigned char field_4140;
    unsigned char unk_4141[3];
    int field_4144;
    unsigned char pad_4148[0x1000];
    int field_5148;
    unsigned char pad_514c[0x100];
    unsigned char field_524c;
    unsigned char field_524d;
    unsigned char field_524e;

    void Initialize();
    void Clear();
    static void NFS_THISCALL Destroy(FEngine*);
    static FEngine* NFS_THISCALL DeleteEntry(FEngine*, unsigned flags);
    void SetJoyPadCount(unsigned char count);
    void ResetInput();
    void SetInputEnabled(unsigned char enabled);

    FELibraryPackage* FindLibraryByHash(int hash);
    FELibraryPackage* FindLibraryByName(const char* name);
    FEPackage* FindIdlePackage(const char* name);
    FEPackage* AddIdlePackage(FEPackage* package);
    FEPackage* RemoveIdlePackage(FEPackage* package);
    FELibraryPackage* AddLibraryPackage(FELibraryPackage* package);
    FELibraryPackage* RemoveLibraryPackage(FELibraryPackage* package);
    void UnloadLibraryPackage(FELibraryPackage* package);
    unsigned char UnloadPackage(FEPackage* package);
    FEPackage* LoadPackage(void* image, unsigned word);
    FEPackage* FindOrLoadLeaf(const char* path, unsigned char kind, void* payload);
    unsigned QueueMessage(void* first, void* second, void* third,
                          void* fourth, void* fifth);
    void QueuePackageCommand(unsigned tag, unsigned rank, unsigned extra);
    void QueuePackagePop();
    FEnginePackageCommand* QueuePackageBits(FEPackage* owner, char flagged,
                                            unsigned mask);
    static void NFS_THISCALL DispatchPackagePadEvents(FEngine* engine, FEPackage* package);
    void DispatchPackagePadEventsBorrowed(FEPackage* const volatile& package);
    void DispatchPackagePointerEvents(FEPackage* package);
    static void NFS_THISCALL UpdatePackagePointerState(FEngine* engine, FEPackage* package,
                                                      PackageMouseState* state, float across, float down);
    void UpdatePackagePointerStateBorrowed(PackagePointerPacket& packet);
    static void NFS_THISCALL AdvanceFrame(FEngine* engine, int elapsed, unsigned unused);
    void AdvanceFrameBorrowed(const volatile int& elapsed);
    void ProcessMessageQueue();
    void ProcessPackageCommands();
};

static_assert(offsetof(FELibraryPackage, references) == 0x1c);
static_assert(offsetof(FELibraryPackage, nameStorage) == 0x38);
static_assert(offsetof(FELibraryPackage, field_64) == 0x64);
static_assert(offsetof(FELibraryPackage, field_68) == 0x68);
static_assert(offsetof(FEngine, pointerSample) == 8);
static_assert(offsetof(FEngine, repeatDebits) == 0x34);
static_assert(sizeof(FEngineMessage) == 0x20);
static_assert(offsetof(FEngineMessage, subject) == 0x14);
static_assert(offsetof(FEngineMessage, key) == 0x18);
static_assert(offsetof(FEngineMessage, extra) == 0x1c);
static_assert(sizeof(FEnginePackageCommand) == 0x20);
static_assert(offsetof(FEnginePackageCommand, flags) == 0x14);
static_assert(offsetof(FEnginePackageCommand, mask) == 0x18);
static_assert(offsetof(FEnginePackageCommand, subject) == 0x1c);
static_assert(sizeof(FEngineList<FEngineMessage>) == 0x10);
static_assert(offsetof(FEngineList<FEngineMessage>, count) == 4);
static_assert(offsetof(FEngineList<FEngineMessage>, tail) == 0xc);
static_assert(sizeof(FEngine) == 0x5250);
static_assert(offsetof(FEngine, unk_80) == 0x80);
static_assert(offsetof(FEngine, widgetRegistry) == 0x4130);
static_assert(offsetof(FEngine, field_4140) == 0x4140);
static_assert(offsetof(FEngine, activePackages) == 0xd8);
static_assert(offsetof(FEngine, idlePackages) == 0xe8);
static_assert(offsetof(FEngine, libraryPackages) == 0xf8);
static_assert(offsetof(FEngine, messages) == 0x4110);
static_assert(offsetof(FEngine, packageCommands) == 0x4120);

static_assert(offsetof(FEngine, field_0) == 0x0);
static_assert(offsetof(FEngine, field_1) == 0x1);
static_assert(offsetof(FEngine, field_2) == 0x2);
static_assert(offsetof(FEngine, field_3) == 0x3);
static_assert(offsetof(FEngine, field_4) == 0x4);
static_assert(offsetof(FEngine, field_8) == 0x8);
static_assert(offsetof(FEngine, field_c) == 0xc);
static_assert(offsetof(FEngine, field_16) == 0x16);
static_assert(offsetof(FEngine, field_28) == 0x28);
static_assert(offsetof(FEngine, field_2c) == 0x2c);
static_assert(offsetof(FEngine, field_30) == 0x30);
static_assert(offsetof(FEngine, field_34) == 0x34);
static_assert(offsetof(FEngine, field_cc) == 0xcc);
static_assert(offsetof(FEngine, field_d0) == 0xd0);
static_assert(offsetof(FEngine, field_d4) == 0xd4);
static_assert(offsetof(FEngine, field_dc) == 0xdc);
static_assert(offsetof(FEngine, field_e0) == 0xe0);
static_assert(offsetof(FEngine, field_e4) == 0xe4);
static_assert(offsetof(FEngine, field_f0) == 0xf0);
static_assert(offsetof(FEngine, field_100) == 0x100);
static_assert(offsetof(FEngine, field_108) == 0x108);
static_assert(offsetof(FEngine, field_10c) == 0x10c);
static_assert(offsetof(FEngine, field_110) == 0x110);
static_assert(offsetof(FEngine, field_4110) == 0x4110);
static_assert(offsetof(FEngine, field_411c) == 0x411c);
static_assert(offsetof(FEngine, field_4124) == 0x4124);
static_assert(offsetof(FEngine, field_4144) == 0x4144);
static_assert(offsetof(FEngine, field_5148) == 0x5148);
static_assert(offsetof(FEngine, field_524c) == 0x524c);
static_assert(offsetof(FEngine, field_524d) == 0x524d);
static_assert(offsetof(FEngine, field_524e) == 0x524e);

}  // namespace nfs::frontend
