#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::car {
struct ExplosionSource {
    unsigned typeName;
    unsigned kind;
    const void* parameters;
};
static_assert(sizeof(ExplosionSource) == 12);

// Proven construction prefix for table8AA7C0, not the SimpleRigidBody6B79xx type.
// The creator allocatesD8; the unknown base/member bytes retain their layout.
struct __attribute__((may_alias)) ExplosionPhysicsObject {
    unsigned primaryTable;
    unsigned char unk_04[4];
    unsigned interfaceTable08;
    unsigned char unk_0c[0x20];
    unsigned interfaceTable2c;
    unsigned char unk_30[8];
    unsigned interfaceTable38;
    unsigned char unk_3c[4];
    unsigned interfaceTable40;
    unsigned char unk_44[0x68];
    unsigned memberTableAc;
    unsigned char unk_b0[4];
    unsigned unk_b4;
    unsigned unk_b8;
    void* bodyHandle;
    unsigned unk_c0;
    unsigned char unk_c4;
    unsigned char unk_c5[3];
    unsigned metadata;
    unsigned metadataScaleBits;
    unsigned char unk_d0;
    unsigned char unk_d1[3];
    unsigned unk_d4;

    static ExplosionPhysicsObject* Construct(void* storage, const void* parameters);
    static ExplosionPhysicsObject* NFS_THISCALL ConstructEntry(
        void*, const void*, unsigned, unsigned, unsigned, unsigned)
        __attribute__((naked, noipa));
    // Existing creator returns the interface at owner+2C, or null.
    static void* Create(const ExplosionSource& source);
    static void* CreateEntry(unsigned, unsigned, const void*) __attribute__((naked, noipa));

    static long double NFS_THISCALL MeasureBodyFromMember(void* face);

    static void Destroy(ExplosionPhysicsObject*);
    static void NFS_THISCALL DestroyEntry(void*) __attribute__((naked, noipa));
    static ExplosionPhysicsObject* Delete(ExplosionPhysicsObject*, unsigned flags);
    static ExplosionPhysicsObject* NFS_THISCALL DeleteEntry(void*, unsigned) __attribute__((naked, noipa));
    static ExplosionPhysicsObject* NFS_THISCALL DeleteFrom08(void*, unsigned) __attribute__((naked, noipa));
    static ExplosionPhysicsObject* NFS_THISCALL DeleteFrom2c(void*, unsigned) __attribute__((naked, noipa));
    static ExplosionPhysicsObject* NFS_THISCALL DeleteFrom38(void*, unsigned) __attribute__((naked, noipa));
    static ExplosionPhysicsObject* NFS_THISCALL DeleteFrom40(void*, unsigned) __attribute__((naked, noipa));
    static ExplosionPhysicsObject* NFS_THISCALL DeleteFromAc(void*, unsigned) __attribute__((naked, noipa));

private:
    struct DestructionFrame;
    struct Destruction;
    static void DestroyIncoming(ExplosionPhysicsObject*, DestructionFrame*)
        __attribute__((noipa, force_align_arg_pointer));
    static void RunDestruction(void*);
    static void ReleaseDestruction(void*);
    static ExplosionPhysicsObject* DeleteIncoming(ExplosionPhysicsObject*, const volatile unsigned char*)
        __attribute__((noipa, force_align_arg_pointer));
    struct ConstructionFrame;
    struct Construction;
    struct FactoryFrame;
    struct Factory;
    static ExplosionPhysicsObject* ConstructIncoming(
        ExplosionPhysicsObject*, ConstructionFrame*, volatile unsigned*, volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static void RunConstruction(void*);
    static void ReleaseConstruction(void*);
    static void ReleaseBase(void*);
    static void ReleaseMember(void*);
    void PublishParameters(const void*);
    void BuildBody(Construction&, const void*);
    void CaptureBodyMetadata();
    static void* CreateIncoming(FactoryFrame*, volatile unsigned*, volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static void* BuildFactory(Factory&);
    static void RunFactory(void*);
    static void ReleaseFactory(void*);
};
static_assert(offsetof(ExplosionPhysicsObject, interfaceTable08) == 8);
static_assert(offsetof(ExplosionPhysicsObject, interfaceTable2c) == 0x2c);
static_assert(offsetof(ExplosionPhysicsObject, interfaceTable38) == 0x38);
static_assert(offsetof(ExplosionPhysicsObject, interfaceTable40) == 0x40);
static_assert(offsetof(ExplosionPhysicsObject, memberTableAc) == 0xac);
static_assert(offsetof(ExplosionPhysicsObject, unk_b4) == 0xb4);
static_assert(offsetof(ExplosionPhysicsObject, unk_b8) == 0xb8);
static_assert(offsetof(ExplosionPhysicsObject, bodyHandle) == 0xbc);
static_assert(offsetof(ExplosionPhysicsObject, unk_c0) == 0xc0);
static_assert(offsetof(ExplosionPhysicsObject, unk_c4) == 0xc4);
static_assert(offsetof(ExplosionPhysicsObject, metadata) == 0xc8);
static_assert(offsetof(ExplosionPhysicsObject, metadataScaleBits) == 0xcc);
static_assert(offsetof(ExplosionPhysicsObject, unk_d0) == 0xd0);
static_assert(offsetof(ExplosionPhysicsObject, unk_d4) == 0xd4);
static_assert(sizeof(ExplosionPhysicsObject) == 0xd8);
} // namespace nfs::car
