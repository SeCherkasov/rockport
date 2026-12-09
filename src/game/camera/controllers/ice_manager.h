#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::camera {

struct __attribute__((may_alias)) ICEPlaybackNames {
    const char* volatile group;
    const char* volatile text;
};
#if defined(__i386__)
static_assert(sizeof(ICEPlaybackNames) == 8);
#endif

struct ICENode;
struct ICEPoolNode;
struct __attribute__((may_alias)) ICELinks {
    ICENode* volatile next;
    ICENode* volatile previous;
};
struct __attribute__((may_alias)) ICERecord {
    volatile unsigned key;
    volatile unsigned kind;
    volatile unsigned linkedCount;
    ICELinks links;

    static void* NFS_THISCALL DeleteArrayOrObject(ICERecord* self, unsigned flags)
        __attribute__((force_align_arg_pointer));

    ICERecord* Initialize();
    void ClearNodes();
    void DestroyNodes();
    ICENode* NodeAt(unsigned index);
    void SweepOwnedNodes();
    ICENode* FindNamedNode(const char* name);
};
// A captured array and signed count. Address stepping uses native 32-bit wrap.
struct ICERecordRange {
    ICERecord* data;
    int count;
    ICERecord* Find(unsigned key) const;
    unsigned CountLinked() const;
};

struct __attribute__((may_alias)) ICENode {
    ICELinks links;
    void* volatile owner;
    volatile short entryCount;
    unsigned char unknown0E[8];
    volatile unsigned char owned;
};
// Pool entries expose ownership at 0x0E; record-list nodes use 0x16 instead.
// This is an observed prefix, not the complete allocation size.
struct __attribute__((may_alias)) ICEPoolNode {
    ICELinks links;
    unsigned char unknown08[6];
    volatile unsigned char owned;
};
#if defined(__i386__)
static_assert(offsetof(ICEPoolNode, owned) == 0x0e);
#endif

struct __attribute__((may_alias)) ICENodePool {
    volatile int count;
    ICELinks links;

    ICENodePool* Initialize();
    void Clear();
    void DestroyNodes();
    ICEPoolNode* NodeAt(unsigned index);
    void SweepOwnedNodes();
};
#if defined(__i386__)
static_assert(sizeof(ICERecord) == 0x14);
#endif
#if defined(__i386__)
static_assert(offsetof(ICENode, entryCount) == 0x0c);
#endif
#if defined(__i386__)
static_assert(offsetof(ICENode, owned) == 0x16);
#endif
#if defined(__i386__)
static_assert(sizeof(ICENodePool) == 0x0c);
#endif

// The observed prefix, not a claim about the complete object extent. Legacy
// field aliases keep the already accepted readers on the same physical words.
struct __attribute__((may_alias)) ICEManager {
    union { ICERecord* volatile groupRecords; void* field_0; };
    union { ICERecord* volatile kind1Records; void* field_4; };
    union { ICERecord* volatile fallbackRecords; void* field_8; };
    union { ICERecord* volatile playbackRecords; void* field_c; };
    union { ICENodePool* volatile nodePool; void* field_10; };
    union { volatile int groupCount; int field_14; };
    union { volatile int kind1Count; int field_18; };
    union { volatile int fallbackCount; int field_1c; };
    union { volatile int playbackCount; int field_20; };
    union { void* volatile activeTrack; void* field_24; };
    union { volatile int heightHoldCount; int field_28; };
    volatile int selectedNodeIndex;
    volatile int selectedRecordIndex;
    unsigned char unknown34[0x10];
    volatile unsigned selectedRecordKind;
    unsigned char unknown48[8];
    union { volatile float referenceHeight; float field_50; };
    union { volatile float spanStart; float field_54; };
    union { volatile float spanDuration; float field_58; };
    unsigned char unknown5C[4];
    union { volatile unsigned playbackGroup; unsigned field_60; };
    union { char playbackName[13]; char field_64[13]; };
    union { char nameTerminator; char field_71; };
    unsigned char unknown72[6];
    union { volatile unsigned char useGameTicks; unsigned char field_78; };

    void ClearTransientNodes();
    static unsigned HandleMessage(void* message);

    ICERecordRange Records(unsigned kind);
    ICERecord* FindRecord(unsigned kind, unsigned key);
    ICERecord* FindRecordInKind(unsigned kind, unsigned key);
    unsigned CountLinkedRecords(unsigned kind);
    ICERecord* CurrentRecord();
    ICENode* CurrentNode();
    long double ReadNamedValue(const char* const volatile& actualName);
    void RenewHeldTrack();
    unsigned FindGroupPayload(unsigned key);

    static bool WasTrackRecentlyUsed(const void* track);
    static unsigned RememberTrack(const void* track);
    static unsigned ClearRecentTracks();

    static int InitializeAtStartup();
    static void ReleaseGlobalTables();
    ICENodePool* ConstructTables();
    void ReleaseTables();
    ICENode* FindNodeByHash(const volatile unsigned& actualHash);
    void* StartNamedPlayback();
    __attribute__((noipa)) ICERecord* FindOrAddRecord(unsigned kind, unsigned key);
    void AppendNodeBlock(void* block);
    void AdjustPoint(float* const volatile& actualPoint);
    long double SpanProgress();
    void RemoveRecordBlock(void* const volatile& actualBlock);
    void* GetCameraKey(volatile unsigned* actualArguments);
    unsigned ChoosePlayback();
    unsigned SetPlaybackNames(const char* group, const char* text);
    static unsigned SetPlaybackNamesIncoming(ICEManager*, const volatile ICEPlaybackNames*);
    static unsigned NFS_THISCALL SetPlaybackNamesEntry(ICEManager*, const char*, const char*);
};
#if defined(__i386__)
static_assert(offsetof(ICEManager, groupRecords) == 0);
#endif
#if defined(__i386__)
static_assert(offsetof(ICEManager, nodePool) == 0x10);
#endif
#if defined(__i386__)
static_assert(offsetof(ICEManager, groupCount) == 0x14);
#endif
#if defined(__i386__)
static_assert(offsetof(ICEManager, activeTrack) == 0x24);
#endif
#if defined(__i386__)
static_assert(offsetof(ICEManager, heightHoldCount) == 0x28);
#endif
#if defined(__i386__)
static_assert(offsetof(ICEManager, selectedRecordIndex) == 0x30);
#endif
#if defined(__i386__)
static_assert(offsetof(ICEManager, selectedRecordKind) == 0x44);
#endif
#if defined(__i386__)
static_assert(offsetof(ICEManager, referenceHeight) == 0x50);
#endif
#if defined(__i386__)
static_assert(offsetof(ICEManager, spanStart) == 0x54);
#endif
#if defined(__i386__)
static_assert(offsetof(ICEManager, spanDuration) == 0x58);
#endif
#if defined(__i386__)
static_assert(offsetof(ICEManager, playbackGroup) == 0x60);
#endif
#if defined(__i386__)
static_assert(offsetof(ICEManager, playbackName) == 0x64);
#endif
#if defined(__i386__)
static_assert(offsetof(ICEManager, nameTerminator) == 0x71);
#endif
#if defined(__i386__)
static_assert(offsetof(ICEManager, useGameTicks) == 0x78);
#endif

// The array constructor callback keeps the original thiscall0 entry. Native
// 47CAC0 returns the initialized record in full EAX.
ICERecord* NFS_THISCALL InitializeICERecord(ICERecord*);
void NFS_THISCALL DestroyICERecordNodes(void*);
ICENodePool* NFS_THISCALL InitializeICENodePool(ICENodePool*);
void NFS_THISCALL DestroyICENodePool(void*);
void NFS_THISCALL ReleaseICETables(ICEManager*);

// Address-bound callers keep these exact native fronts. Borrowed-cell entries
// acquire the physical original packet before any compiler-generated call.
void* NFS_THISCALL FindByHash_478290(void*, unsigned);
void* NFS_THISCALL StampTrack_4785f0(void*);
void* NFS_THISCALL FindOrAddSlot_4786e0(void*, unsigned, void*);
void NFS_THISCALL AppendNodes(void*, void*);
void NFS_THISCALL SampleView_47b300(void*, float*);
long double NFS_THISCALL Progress_47b3a0(void*);
void NFS_THISCALL DropBlockRecords_47f9f0(void*, void*);
}  // namespace nfs::camera
namespace nfs::world {
void* NFS_THISCALL GetCameraData_47b3f0(void*, int, int);
unsigned NFS_THISCALL ChooseCameraPlaybackTrack_483d30(void*);
}
namespace nfs::sweep38 {
void* NFS_THISCALL ConstructTables_47f310(void*);
}
