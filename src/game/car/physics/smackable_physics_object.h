#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::car {

// Proven construction prefix for table8AA6D0; factory6895A0 allocates14C.
// Existing borrowed methods retain their offsets; unknown bytes stay opaque.
struct __attribute__((may_alias)) SmackablePhysicsObject {
    unsigned field_0;
    unsigned char pad_4[0x4];
    unsigned field_8;
    unsigned char pad_c[0x20];
    unsigned field_2c;
    void* field_30;
    void* field_34;
    unsigned field_38;
    unsigned char pad_3c[0x4];
    unsigned field_40;
    unsigned char pad_44[0x64];
    void* field_a8;
    unsigned field_ac;
    void* field_b0;
    unsigned field_b4;
    void* field_b8;
    unsigned field_bc;
    unsigned field_c0;
    void* field_c4;
    unsigned field_c8;
    void* field_cc;
    unsigned char pad_d0[0x8];
    void* field_d8;
    unsigned char pad_dc[0x8];
    unsigned field_e4;
    float field_e8;
    unsigned field_ec;
    unsigned char pad_f0[0x4];
    float field_f4;
    unsigned field_f8;
    float field_fc;
    unsigned char field_100;
    unsigned char pad_101[0x3];
    void* field_104;
    void* field_108;
    void* field_10c;
    unsigned char field_110;
    unsigned char field_111;
    unsigned char pad_112[0x2];
    unsigned field_114;
    unsigned field_118;
    unsigned field_11c;
    unsigned field_120;
    unsigned field_124;
    unsigned char pad_128[0x8];
    void* field_130;
    unsigned char pad_134[0x8];
    unsigned field_13c;
    unsigned field_140;
    unsigned field_144;
    unsigned field_148;

    static SmackablePhysicsObject* Construct(void* storage, const void* placement,
        void* instance, void* record, unsigned fourth, void* source,
        unsigned simple, unsigned last);
    static SmackablePhysicsObject* NFS_THISCALL ConstructEntry(
        void*, const void*, void*, void*, unsigned, void*, unsigned, unsigned)
        __attribute__((naked, noipa));
    // Three source words by value; the result is the interface at owner+2C.
    static void* Create(unsigned typeName, unsigned kind, const void* parameters);
    static void* CreateEntry(unsigned, unsigned, const void*) __attribute__((naked, noipa));
    static unsigned NFS_THISCALL CountSimulationTick(SmackablePhysicsObject*, unsigned)
        __attribute__((naked, noipa));

    // Own teardown keeps native cleanup credits and the borrowed frame homes.
    static void Destroy(SmackablePhysicsObject*);
    static void NFS_THISCALL DestroyEntry(void*) __attribute__((naked, noipa));
    static SmackablePhysicsObject* Delete(SmackablePhysicsObject*, unsigned flags);
    static SmackablePhysicsObject* NFS_THISCALL DeleteEntry(void*, unsigned)
        __attribute__((naked, noipa));
    static SmackablePhysicsObject* NFS_THISCALL DeleteFrom08(void*, unsigned) __attribute__((naked, noipa));
    static SmackablePhysicsObject* NFS_THISCALL DeleteFrom2c(void*, unsigned) __attribute__((naked, noipa));
    static SmackablePhysicsObject* NFS_THISCALL DeleteFrom38(void*, unsigned) __attribute__((naked, noipa));
    static SmackablePhysicsObject* NFS_THISCALL DeleteFrom40(void*, unsigned) __attribute__((naked, noipa));
    static SmackablePhysicsObject* NFS_THISCALL DeleteFromAc(void*, unsigned) __attribute__((naked, noipa));
    static SmackablePhysicsObject* NFS_THISCALL DeleteFromB4(void*, unsigned) __attribute__((naked, noipa));
    static SmackablePhysicsObject* NFS_THISCALL DeleteFromC0(void*, unsigned) __attribute__((naked, noipa));
    static SmackablePhysicsObject* NFS_THISCALL DeleteFromC8(void*, unsigned) __attribute__((naked, noipa));

    // The step is transported as its original float argument word.
    void UpdateTimedEffect(unsigned rawStep) __attribute__((noipa));
    bool DrainTimedEffect(unsigned rawStep) __attribute__((noipa));
    static void NFS_THISCALL UpdateTimedEffectEntry(void*, unsigned)
        __attribute__((naked, noipa));
    static bool NFS_THISCALL DrainTimedEffectEntry(void*, unsigned)
        __attribute__((naked, noipa));

    void RefreshBehaviorBindings(const void* message);
    static void NFS_THISCALL RefreshBehaviorBindingsEntry(void*, const void*);

    // These entries receive the render interface at +0xb4.
    static unsigned NFS_THISCALL QueryRenderMember(void* face);
    static long double NFS_THISCALL MeasureRenderMember(void* face);

    // The collision handler and impact listener enter through separate faces.
    static unsigned char NFS_THISCALL HandleContactEntry(
        void* contactFace, const float* normal, void* point, unsigned rawScale, void* other)
        __attribute__((force_align_arg_pointer));
    static void NFS_THISCALL TakeImpactEntry(void* impactFace, const void* record)
        __attribute__((force_align_arg_pointer));
    static void NFS_THISCALL PostImpactSamplesEntry(
        SmackablePhysicsObject*, unsigned strength, float speed, int kind, void* subject)
        __attribute__((force_align_arg_pointer));
    static void NFS_THISCALL SendImpactStimuliEntry(
        SmackablePhysicsObject*, unsigned key, float strength)
        __attribute__((force_align_arg_pointer));

private:
    unsigned char HandleContact(const float* normal, void* point, unsigned rawScale, void* other)
        __attribute__((noipa));
    void TakeImpact(const void* record) __attribute__((noipa));
    void PostImpactSamples(unsigned strength, float speed, int kind, void* subject)
        __attribute__((noipa));
    void SendImpactStimuli(unsigned key, float strength) __attribute__((noipa));

    static void UpdateTimedEffectIncoming(SmackablePhysicsObject*,
        const volatile unsigned*, volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static bool DrainTimedEffectIncoming(SmackablePhysicsObject*,
        const volatile unsigned*) __attribute__((noipa, force_align_arg_pointer));

    struct DestructionFrame;
    struct Destruction;
    static void DestroyIncoming(SmackablePhysicsObject*, DestructionFrame*)
        __attribute__((noipa, force_align_arg_pointer));
    static void RunDestruction(void*);
    static void ReleaseDestruction(void*);
    static void ReleaseDestructionCredit(void*);
    static void RestoreDestructionTables(Destruction&);
    static void ReleaseOwnedResources(Destruction&);
    static void ReleaseRegisteredInterfaces(Destruction&);
    static SmackablePhysicsObject* DeleteIncoming(SmackablePhysicsObject*, const volatile unsigned char*)
        __attribute__((noipa, force_align_arg_pointer));
    struct ConstructionFrame;
    struct Construction;
    struct FactoryFrame;
    struct Factory;
    static SmackablePhysicsObject* ConstructIncoming(SmackablePhysicsObject*,
        ConstructionFrame*, volatile unsigned*, volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static void RunConstruction(void*);
    static void ReleaseConstruction(void*);
    static void ReleaseConstructionCredit(void*);
    static void InitializeMembers(Construction&);
    static void InitializeStorage(Construction&);
    static void BuildPrimaryBodies(Construction&);
    static void BuildExtraBodies(Construction&);
    static void PublishBindings(Construction&);
    static void* CreateIncoming(FactoryFrame*, volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static void* BuildFactory(Factory&);
    static void RunFactory(void*);
    static void ReleaseFactory(void*);
    static void ReleaseFactoryCredit(void*);
    void* BindPlayerBehavior();
    void PublishPlayerLevel(void* player);
    void PublishPlayerRecord();
    void BindTrackBehavior();
};

static_assert(offsetof(SmackablePhysicsObject, field_0) == 0x0);
static_assert(offsetof(SmackablePhysicsObject, field_8) == 0x8);
static_assert(offsetof(SmackablePhysicsObject, field_2c) == 0x2c);
static_assert(offsetof(SmackablePhysicsObject, field_30) == 0x30);
static_assert(offsetof(SmackablePhysicsObject, field_34) == 0x34);
static_assert(offsetof(SmackablePhysicsObject, field_38) == 0x38);
static_assert(offsetof(SmackablePhysicsObject, field_40) == 0x40);
static_assert(offsetof(SmackablePhysicsObject, field_a8) == 0xa8);
static_assert(offsetof(SmackablePhysicsObject, field_ac) == 0xac);
static_assert(offsetof(SmackablePhysicsObject, field_b0) == 0xb0);
static_assert(offsetof(SmackablePhysicsObject, field_b4) == 0xb4);
static_assert(offsetof(SmackablePhysicsObject, field_b8) == 0xb8);
static_assert(offsetof(SmackablePhysicsObject, field_bc) == 0xbc);
static_assert(offsetof(SmackablePhysicsObject, field_c0) == 0xc0);
static_assert(offsetof(SmackablePhysicsObject, field_c4) == 0xc4);
static_assert(offsetof(SmackablePhysicsObject, field_c8) == 0xc8);
static_assert(offsetof(SmackablePhysicsObject, field_cc) == 0xcc);
static_assert(offsetof(SmackablePhysicsObject, field_d8) == 0xd8);
static_assert(offsetof(SmackablePhysicsObject, field_e4) == 0xe4);
static_assert(offsetof(SmackablePhysicsObject, field_e8) == 0xe8);
static_assert(offsetof(SmackablePhysicsObject, field_ec) == 0xec);
static_assert(offsetof(SmackablePhysicsObject, field_f4) == 0xf4);
static_assert(offsetof(SmackablePhysicsObject, field_f8) == 0xf8);
static_assert(offsetof(SmackablePhysicsObject, field_fc) == 0xfc);
static_assert(offsetof(SmackablePhysicsObject, field_100) == 0x100);
static_assert(offsetof(SmackablePhysicsObject, field_104) == 0x104);
static_assert(offsetof(SmackablePhysicsObject, field_108) == 0x108);
static_assert(offsetof(SmackablePhysicsObject, field_10c) == 0x10c);
static_assert(offsetof(SmackablePhysicsObject, field_110) == 0x110);
static_assert(offsetof(SmackablePhysicsObject, field_111) == 0x111);
static_assert(offsetof(SmackablePhysicsObject, field_114) == 0x114);
static_assert(offsetof(SmackablePhysicsObject, field_118) == 0x118);
static_assert(offsetof(SmackablePhysicsObject, field_11c) == 0x11c);
static_assert(offsetof(SmackablePhysicsObject, field_120) == 0x120);
static_assert(offsetof(SmackablePhysicsObject, field_124) == 0x124);
static_assert(offsetof(SmackablePhysicsObject, field_130) == 0x130);
static_assert(offsetof(SmackablePhysicsObject, field_13c) == 0x13c);
static_assert(offsetof(SmackablePhysicsObject, field_140) == 0x140);
static_assert(offsetof(SmackablePhysicsObject, field_144) == 0x144);
static_assert(offsetof(SmackablePhysicsObject, field_148) == 0x148);

static_assert(sizeof(SmackablePhysicsObject) == 0x14c);
}  // namespace nfs::car
