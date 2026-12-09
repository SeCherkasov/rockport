#pragma once
#include "game/sim/player/player_controls.h"

#include "core/original.h"
#include "game/sim/object.h"
#include <cstddef>

namespace nfs::sim {
struct LocalPlayerEntries;
struct LocalPlayerLifecycleEntries;

// Observed whole-object prefix. Secondary entry origins are +8 (task),
// +0x2c (entity), +0x38 (attachment), +0x4c (controls), +0x54 (collision).
// The prefix does not establish an allocation size or a derived hierarchy.
struct __attribute__((may_alias)) LocalPlayer {
    union { unsigned char pad_0[0x2c]; SimObject object; };
    union { void* field_2c; void* volatile entityTable; };
    union {
        unsigned char pad_30[0x28];
        struct {
            unsigned char unknown30[0x14];
            void* volatile heldEntity;
            union {
                unsigned char unknown48[0x10];
                struct {
                    void* volatile entityObserver;
                    PlayerControls controlsInterface;
                    unsigned volatile collisionTable;
                };
            };
        };
    };
    union { void* field_58; void* volatile feedback; };
    union { void* field_5c; void* volatile steeringInput; };
    union { unsigned char pad_60[4]; volatile unsigned renderPort; };
    union { int field_64; volatile int controllerPort; };
    union { int field_68; volatile int settingsIndex; };
    union { unsigned char unknown6c[4]; unsigned volatile unknownWord6c; };
    volatile unsigned zoneNameHash;
    union { void* field_74; void* volatile hud; };
    union { unsigned field_78; volatile unsigned taskToken; };
    union { void* field_7c; void* volatile attachmentListener; };
    union { unsigned char field_80; volatile unsigned char gameBreakerEnabled; };
    unsigned char pad_81[3];
    union { float field_84; volatile float gameBreakerLevel;
            unsigned volatile gameBreakerLevelWord; };
    union { int field_88; volatile int lastActivityKey; };

    static LocalPlayer& FromInterface(void* face, unsigned offset) {
        return *reinterpret_cast<LocalPlayer*>(reinterpret_cast<unsigned>(face) - offset);
    }
    void* Interface(unsigned offset) const {
        return reinterpret_cast<void*>(reinterpret_cast<unsigned>(this) + offset);
    }
    static LocalPlayer* Initialize(void* storage);
    void Destroy();
    LocalPlayer* Delete(unsigned flags);
    void* GetSettings() const;
    void* GetForceFeedback() const;
    void* GetSteeringDevice() const;
    void SetRenderPort(unsigned port);
    unsigned GetRenderPort() const;
    int GetSettingsIndex() const;
    void SetSettingsIndex(int index);
    void* GetHud() const;
    int GetControllerPort() const;
    unsigned char InGameBreaker() const;
    void SetHud(unsigned type);
    void SetGameBreaker(unsigned char on);
    bool IsGameBreakerClear() const;
    void ResetGameBreaker(unsigned full);
    bool CanDoGameBreaker();
    bool ToggleGameBreaker();
    void AdvanceGameBreaker(float fall, float rise);
    bool CanDoForceFeedback();
    bool OnTask(unsigned task, float dt);
    void UpdateHud(float dt);
    void UpdateForceFeedback();
    void UpdateZoneNotice();
    void SetControllerPort(int port);
    void OnCollision(void* info);
    void OnDetached(void* object);
    void OnAttached(void* object);

private:
    friend struct LocalPlayerEntries;
    friend struct LocalPlayerLifecycleEntries;
    LocalPlayer* DeleteArgument(const volatile unsigned& flags);
    void SetHudArgument(volatile unsigned& type);
    void SetGameBreakerArgument(volatile unsigned& on);
    void ResetGameBreakerArgument(volatile unsigned& full);
    void AdvanceGameBreakerArguments(const volatile float& fall,
                                     const volatile float& rise);
    void UpdateHudArgument(const volatile unsigned& dtWord);
    bool OnTaskArguments(volatile unsigned& task, const volatile float& dt);
};

static_assert(sizeof(LocalPlayer) == 0x8c);
static_assert(offsetof(LocalPlayer, entityTable) == 0x2c);
static_assert(offsetof(LocalPlayer, heldEntity) == 0x44);
static_assert(offsetof(LocalPlayer, controlsInterface) == 0x4c);
static_assert(offsetof(LocalPlayer, collisionTable) == 0x54);
static_assert(offsetof(LocalPlayer, feedback) == 0x58);
static_assert(offsetof(LocalPlayer, steeringInput) == 0x5c);
static_assert(offsetof(LocalPlayer, renderPort) == 0x60);
static_assert(offsetof(LocalPlayer, controllerPort) == 0x64);
static_assert(offsetof(LocalPlayer, settingsIndex) == 0x68);
static_assert(offsetof(LocalPlayer, zoneNameHash) == 0x70);
static_assert(offsetof(LocalPlayer, hud) == 0x74);
static_assert(offsetof(LocalPlayer, taskToken) == 0x78);
static_assert(offsetof(LocalPlayer, attachmentListener) == 0x7c);
static_assert(offsetof(LocalPlayer, gameBreakerEnabled) == 0x80);
static_assert(offsetof(LocalPlayer, gameBreakerLevel) == 0x84);
static_assert(offsetof(LocalPlayer, field_88) == 0x88);
static_assert(offsetof(LocalPlayer, lastActivityKey) == 0x88);
}  // namespace nfs::sim
