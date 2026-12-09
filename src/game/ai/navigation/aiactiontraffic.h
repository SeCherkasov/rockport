#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::ai {

// AIActionTraffic, as its methods read it. Offsets and types are from the
// bodies at 0x004068F0, 0x00406930, 0x00406A90, 0x00411820, 0x00411A70,
// 0x00411CF0, 0x0041FE30, 0x00420040, 0x00420130 (the listener at +0x48,
// counted back), 0x00420180. Factory41FFD0 and scalar41FFA0 prove B8 bytes.
// The field at +0x68 is from the body at 0x00411700.
struct __attribute__((may_alias)) AIActionTraffic {
    unsigned field_0;
    unsigned char pad_4[0x4];
    unsigned field_8;
    unsigned char pad_c[0x24];
    union { void* volatile owner; void* field_30; };
    unsigned char pad_34[0x8];
    union { void* volatile actor; void* field_3c; };
    union { void* volatile vehicle; void* field_40; };
    unsigned unknown44;
    volatile unsigned listenerTable;
    union { volatile unsigned char collisionEnabled; unsigned char field_4c; };
    union { volatile unsigned char collisionReported; unsigned char field_4d; };
    union { volatile unsigned char overrideSpeed; unsigned char field_4e; };
    unsigned char unknown4f;
    volatile float minimumSpeed;
    volatile float maximumSpeed;
    union { volatile unsigned char specialDriver; unsigned char field_58; };
    unsigned char pad_59[0x3];
    union { void* volatile navigator; void* field_5c; };
    union { void* volatile controller; void* field_60; };
    union { volatile unsigned subscription; void* field_64; };
    union { void* volatile levels; void* field_68; };
    float field_6c;
    unsigned char pad_70[0x2c];
    float field_9c;
    float field_a0;
    float field_a4;
    float field_a8;
    union { volatile int accidentState; int field_ac; };
    union { volatile float accidentTimer; unsigned char pad_b0[4]; };
    union { volatile int resetCount; int field_b4; };

    static void* Create(const volatile unsigned& actualOwner);
    void* Destroy();
    void* Delete(const volatile unsigned& actualFlags);
    unsigned CanBeAttempted();

    static AIActionTraffic* Construct(void* storage, void* const* const& owner, unsigned priority);
    void InitializeTrafficLayout();
    void RegisterCollisionListener();
    void BindTrafficComponents(void* const* ownerRecord);
    bool IsFinished();
    void SetSpeedMessage(void* const& messageCell);
    void RefreshTrafficComponent(void* event);
    void Begin();
    void EnableTrafficDriving();
    void RestoreLevelSpeeds();
    void OnAccident(unsigned other, const void* probe);
    void* FindAccidentVehicle(unsigned other);
    void EnterAccidentState();
    void OnCollision(void* const& collisionCell);
};

static_assert(sizeof(AIActionTraffic) == 0xb8);
static_assert(offsetof(AIActionTraffic, field_0) == 0x0);
static_assert(offsetof(AIActionTraffic, field_8) == 0x8);
static_assert(offsetof(AIActionTraffic, field_30) == 0x30);
static_assert(offsetof(AIActionTraffic, field_3c) == 0x3c);
static_assert(offsetof(AIActionTraffic, field_40) == 0x40);
static_assert(offsetof(AIActionTraffic, field_4c) == 0x4c);
static_assert(offsetof(AIActionTraffic, field_4d) == 0x4d);
static_assert(offsetof(AIActionTraffic, field_4e) == 0x4e);
static_assert(offsetof(AIActionTraffic, field_58) == 0x58);
static_assert(offsetof(AIActionTraffic, field_5c) == 0x5c);
static_assert(offsetof(AIActionTraffic, field_60) == 0x60);
static_assert(offsetof(AIActionTraffic, field_64) == 0x64);
static_assert(offsetof(AIActionTraffic, field_68) == 0x68);
static_assert(offsetof(AIActionTraffic, field_6c) == 0x6c);
static_assert(offsetof(AIActionTraffic, field_9c) == 0x9c);
static_assert(offsetof(AIActionTraffic, field_a0) == 0xa0);
static_assert(offsetof(AIActionTraffic, field_a4) == 0xa4);
static_assert(offsetof(AIActionTraffic, field_a8) == 0xa8);
static_assert(offsetof(AIActionTraffic, field_ac) == 0xac);
static_assert(offsetof(AIActionTraffic, field_b4) == 0xb4);

}  // namespace nfs::ai

static_assert(offsetof(nfs::ai::AIActionTraffic, listenerTable) == 0x48);
static_assert(offsetof(nfs::ai::AIActionTraffic, minimumSpeed) == 0x50);
static_assert(offsetof(nfs::ai::AIActionTraffic, maximumSpeed) == 0x54);
static_assert(offsetof(nfs::ai::AIActionTraffic, accidentTimer) == 0xb0);
