#pragma once

#include "game/message/queues/actionqueue.h"
#include "game/input/player/player_input.h"
#include "game/input/player/player_interface.h"

#include <cstddef>

namespace nfs::input {

// Physical vehicle-controls view at InputPlayer+0x48. Its prefix remains
// supplied by PInput; no C++ inheritance relationship is assumed.
struct InputPlayerControls {
    unsigned char unk_00[0x2c8];
    unsigned field_2c8;
    unsigned field_2cc;
    unsigned field_2d0;
    unsigned field_2d4;
    unsigned field_2d8;
    unsigned field_2dc;
    unsigned field_2e0;
};

struct __attribute__((may_alias)) InputPlayer {
    void Initialize(void* parameters);
    void Destroy();
    InputPlayer* Delete(const unsigned& flags);
    static InputPlayer* NFS_THISCALL DeleteEntry(InputPlayer*, unsigned)
        __attribute__((naked, noipa));
    static InputPlayer* Create(unsigned parameters);

    void ResetControls();
    void Simulate();
    void SetBlocked(unsigned char wanted);
    unsigned char IsBlocked() const;
    bool IsAutomaticShift();
    unsigned HasAuxiliaryControl() const;
    unsigned HasSecondaryControl() const;
    bool ShiftBy(int direction);
    void ApplyBrakeAssist(const unsigned& throttleWord,
                          const unsigned& brakeWord);
    void ApplyDirectionAssist(const unsigned& throttleWord,
                              const unsigned& brakeWord);
    void FetchInput();

    static InputPlayer* FromControls(void* controls) {
        return reinterpret_cast<InputPlayer*>(
            reinterpret_cast<unsigned>(controls) - 0x48u);
    }
    static InputPlayer* FromPlayerInterface(void* player) {
        return reinterpret_cast<InputPlayer*>(
            reinterpret_cast<unsigned>(player) - 0x74u);
    }
    void* Controls() { return &controlTable; }
    void* PlayerInterface() { return &playerTable; }

    union {
        PlayerInput input;
        struct {
            unsigned vtable;
            unsigned unk_04;
            unsigned secondaryTable;
            unsigned char unk_0c[0x28];
            void* owner;
            unsigned char unk_38[0x10];
            unsigned controlTable;
            unsigned char unk_4c[0x28];
        };
    };
    union {
        ::nfs::input::PlayerInterface registeredPlayer;
        struct {
            unsigned playerTable;
            void* registrationList;
            void* vehicleInterface;
            void* secondaryInterface;
        };
    };
    message::ActionQueue actions;
    unsigned unk_310;
    float steeringPositive;
    float steeringNegative;
    float gas;
    float brake;
    float unk_324;
    float unk_328;
    unsigned char blocked;
    unsigned char unk_32d[3];
};

static_assert(sizeof(InputPlayerControls) == 0x2e4);
static_assert(offsetof(InputPlayerControls, field_2dc) == 0x2dc);
static_assert(sizeof(InputPlayer) == 0x330);
static_assert(offsetof(InputPlayer, owner) == 0x34);
static_assert(offsetof(InputPlayer, controlTable) == 0x48);
static_assert(offsetof(InputPlayer, playerTable) == 0x74);
static_assert(offsetof(InputPlayer, registrationList) == 0x78);
static_assert(offsetof(InputPlayer, vehicleInterface) == 0x7c);
static_assert(offsetof(InputPlayer, secondaryInterface) == 0x80);
static_assert(offsetof(InputPlayer, actions) == 0x84);
static_assert(offsetof(InputPlayer, unk_310) == 0x310);
static_assert(offsetof(InputPlayer, steeringPositive) == 0x314);
static_assert(offsetof(InputPlayer, steeringNegative) == 0x318);
static_assert(offsetof(InputPlayer, gas) == 0x31c);
static_assert(offsetof(InputPlayer, brake) == 0x320);
static_assert(offsetof(InputPlayer, unk_324) == 0x324);
static_assert(offsetof(InputPlayer, unk_328) == 0x328);
static_assert(offsetof(InputPlayer, blocked) == 0x32c);

}  // namespace nfs::input
