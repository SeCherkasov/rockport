#pragma once

#include "core/original.h"
#include "game/attrib/collections/collection_handle.h"

#include <cstddef>

namespace nfs::sim {
struct SimAttachments;
}

namespace nfs::car {

// The third list sentinel is allocated as 12 bytes by 0x00674A50.
// 0x0067B450/0x0067B480 read next and the independent object receiver.
struct PhysicsObjectObserverNode {
    PhysicsObjectObserverNode* next;
    PhysicsObjectObserverNode* previous;
    void* object;
};
static_assert(offsetof(PhysicsObjectObserverNode, previous) == 0x4);
static_assert(offsetof(PhysicsObjectObserverNode, object) == 0x8);
static_assert(sizeof(PhysicsObjectObserverNode) == 0xc);

// PhysicsObject, counted from the start of the object. The constructor
// 0x00686790 and the destructor 0x00686C20 lay its tables at +0x00
// (0x008AA5B0), +0x08 (0x008AA5A8), +0x2C (0x008AA518), +0x38 (0x008AA4F8)
// and +0x40 (0x008AA4DC). The tracked companion pointer +0x84 and the
// attachment holder +0xA8 are read by 0x006697C0, 0x00669820, 0x00670820
// and 0x00686B20; both constructors clear/store them. The bodies of the +0x2C table (0x00669520,
// 0x006697C0, 0x00669820, 0x00670800, 0x00670820, 0x00676FD0, 0x00677070,
// 0x00686A50) step back by 0x2C; ResetBehavior 0x00684A80 is called with
// the start (0x00685810 passes `lea esi,[ebx-0xac]` from PVehicle's +0xAC
// table). The size is not known.
struct PhysicsObject {
    // The receiver is a published face, not the enclosing object.
    template <unsigned FaceOffset>
    static const float* NFS_THISCALL PositionFromFace(const void*)
        __attribute__((naked, noipa));
    static attrib::CollectionHandle* NFS_THISCALL AttributesEntry(void* attachmentFace)
        __attribute__((naked, noipa));
    static attrib::CollectionHandle* NFS_THISCALL AttributesFromSecondaryEntry(void* secondaryFace)
        __attribute__((naked, noipa));

    static void* NFS_THISCALL InitializeFromRecord(
        void* self, void* record, void* carried_5c, void* override_8c, int kind)
        __attribute__((force_align_arg_pointer));
    static void* NFS_THISCALL InitializeFromNames(
        void* self, const char* class_name, const char* collection_name,
        void* carried_5c, void* carried_60, void* override_8c)
        __attribute__((force_align_arg_pointer));

    // Complete teardown; the native entry has no defined C++ reply.
    static void NFS_THISCALL Destroy(void* self)
        __attribute__((force_align_arg_pointer));

    // Native scalar deletion takes the flags word by value.
    static void* NFS_THISCALL Delete(void* self, unsigned flags)
        __attribute__((force_align_arg_pointer));

    // Native 0x00670820 receives the interface subobject at whole +0x2C.
    // Only AL is the reply; the upper EAX bits have no value contract.
    static bool NFS_THISCALL AttachNative(void* self, void* subject)
        __attribute__((force_align_arg_pointer));

    union {
        unsigned char pad_0[0x60];
        struct {
            unsigned char unk_00[0x30];
            void* field_30;
            unsigned char unk_34[0x2c];
        };
    };
    unsigned field_60;
    attrib::CollectionHandle attributes;
    void* field_78;
    unsigned char pad_7c[0x4];
    void* field_80;
    void* field_84;
    union {
        unsigned char pad_88[0xc];
        struct { void* field_88; unsigned field_8c; unsigned char unk_90[4]; };
    };
    void* field_94;
    unsigned char pad_98[0x8];
    PhysicsObjectObserverNode* field_a0;
    unsigned char pad_a4[0x4];
    ::nfs::sim::SimAttachments* field_a8;

    // Borrows the input key only long enough to copy its first word.
    bool ResetBehavior(const unsigned* key);

    void OnBehaviorChanged(const void* message);

    // Replace the tracked pair, then forward to the freshly read delegate.
    bool AttachSubject(void* subject);

private:
    static void ConstructPhysicsInterfaces(void* self);
    static void InitializePhysicsStorage(void* self, void* collection,
                                         void* carried_5c, void* carried_60);
    static void InitializePhysicsObservers(void* self, void* override_8c);

    static void RestoreDestructionTables(void* self, unsigned char* sub);
    static void ReleaseRuntimeBindings(void* self, unsigned char* sub);
    static void ReleaseOwnedContainers(PhysicsObject* obj, unsigned char* base);
    static void RetireBaseInterfaces(void* self, unsigned char* base, unsigned char* sub);

    struct BehaviorNoticeFrame;
    void PublishBehaviorTransform(void* source);
    void DispatchBehaviorMessage(const void* message);
    static void PostBehaviorNotice(void* payload);
    static void RetireBehaviorNotice(void* payload);
};
static_assert(offsetof(PhysicsObject, field_30) == 0x30);
static_assert(offsetof(PhysicsObject, field_60) == 0x60);
static_assert(offsetof(PhysicsObject, attributes) == 0x64);
static_assert(offsetof(PhysicsObject, field_78) == 0x78);
static_assert(offsetof(PhysicsObject, field_80) == 0x80);
static_assert(offsetof(PhysicsObject, field_84) == 0x84);
static_assert(offsetof(PhysicsObject, field_88) == 0x88);
static_assert(offsetof(PhysicsObject, field_8c) == 0x8c);
static_assert(offsetof(PhysicsObject, field_94) == 0x94);
static_assert(offsetof(PhysicsObject, field_a0) == 0xa0);
static_assert(offsetof(PhysicsObject, field_a8) == 0xa8);

}  // namespace nfs::car
