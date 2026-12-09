#include "game/input/player/input_player_name.h"
#include "game/camera/controllers/camera_frame_state.h"
#include "game/init/original_data/objects.h"
#include "game/message/events/event_record_storage.h"
#include "game/sim/registered_interface.h"
#include "game/camera/controllers/cameraai_director.h"
#include "game/input/player/input_player.h"

#include "core/original.h"
#include "game/frontend/settings/option_records.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
void* NFS_THISCALL FirstListOwner_410d40(void* self);
}
namespace nfs::frontend {
void NFS_THISCALL StepMode_5a3850(void* self, int direction);
}

namespace nfs::input {
namespace {

template <class T>
volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T ReadGlobal(unsigned address) {
    return *reinterpret_cast<const volatile T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(At<void*>(object, 0u), offset);
}

void CopyActionValue(float* target, const float* source) {
    __asm__ volatile("flds %1\n\tfstps %0"
                     : "=m"(*target) : "m"(*source));
}

using RawWord __attribute__((may_alias)) = unsigned;
unsigned ReadWord(void* base, unsigned offset) {
    return *reinterpret_cast<const volatile RawWord*>(
        reinterpret_cast<unsigned>(base) + offset);
}

void TakeAction(float* target, void* action) {
    const float* const source = action != nullptr
        ? reinterpret_cast<const float*>(reinterpret_cast<unsigned>(action) + 8u)
        : &NFS_OBJ(sharedFloatZero);
    CopyActionValue(target, source);
}

using Plain = void NFS_THISCALL(void*);
using Test = unsigned char NFS_THISCALL(void*);
using Get = void* NFS_THISCALL(void*);
using SetWord = void NFS_THISCALL(void*, unsigned);
using SetByte = void NFS_THISCALL(void*, unsigned char);
using Port = int NFS_THISCALL(void*);
using Mode = void* NFS_THISCALL(void*);
using Accept = unsigned char NFS_THISCALL(void*, void**);
using StepMode = void NFS_THISCALL(void*, int);
using NewEvent = void*(unsigned);
using FreeFailedEvent = void(void*, unsigned);

struct EventAllocation {
    InputPlayer* player;
    void* volatile block = nullptr;
    volatile bool armed = false;
};

void ReleaseBrakeEvent(void* payload) {
    auto& event = *static_cast<EventAllocation*>(payload);
    if (event.armed) {
        event.armed = false;
        CodeAt<FreeFailedEvent>(0x00627420u)(event.block, 0xcu);
    }
}

void CreateBrakeEvent(void* payload) {
    auto& event = *static_cast<EventAllocation*>(payload);
    event.block = CodeAt<NewEvent>(0x00627400u)(0xcu);
    event.armed = true;
    void* const block = event.block;
    if (block != nullptr) {
        void* const owner = static_cast<volatile InputPlayer*>(event.player)->owner;
        ::nfs::message::EventRecordStorage::InitializeOne(
            block,
            NFS_AT_INT(rdata_008A717C, __builtin_offsetof(::nfs::copy::Rdata_008A717C, field_10)),
            reinterpret_cast<void*>(At<unsigned>(owner, 8u)));
    }
    event.armed = false;
}

}  // namespace

void InputPlayer::FetchInput() {
    void* const self = PlayerInterface();
    auto* const fields = static_cast<volatile InputPlayer*>(this);
    if (fields->blocked != 0) {
        Slot<Plain>(self, 0xc)(self);
        return;
    }
    void* const drag = fields->vehicleInterface;
    if (drag != nullptr && Slot<Test>(drag, 0x74)(drag) != 0) {
        void* const vehicle = Controls();
        Slot<Plain>(vehicle, 0x4)(vehicle);
        Slot<SetWord>(vehicle, 0x1c)(vehicle, 0x3f800000u);
        return;
    }

    void* const owner = fields->owner;
    void* const player = Slot<Get>(owner, 0x20)(owner);
    auto* const queue = &actions;
    if (player == nullptr ||
        Slot<Get>(player, 0x14)(player) == nullptr) {
        queue->SetPort(-1);
        queue->SetConfig(0u, reinterpret_cast<const char*>(::nfs::input::kInputPlayerTypeName.Address()));
        return;
    }

    unsigned char wheel = 0;
    if (Slot<Get>(player, 0x3c)(player) != nullptr) {
        void* const device = Slot<Get>(player, 0x3c)(player);
        wheel = Slot<Test>(device, 0xc)(device) != 0 ? 1 : 0;
    }
    void* const settings = Slot<Get>(player, 0x14)(player);
    queue->SetPort(Slot<Port>(player, 0x34)(player));
    queue->SetConfig(
        static_cast<frontend::PlayerSettings*>(settings)->ControllerAttributes(
            1, wheel),
        reinterpret_cast<const char*>(::nfs::input::kInputPlayerTypeName.Address()));

    unsigned char running = 1;
    void* const pause = fields->secondaryInterface;
    if (pause != nullptr && Slot<Test>(pause, 0xc)(pause) != 0) {
        running = 0;
    }
    unsigned char allowed = 1;
    unsigned char* const mode = static_cast<unsigned char*>(
        ::nfs::Named<Mode>(&::nfs::ai::FirstListOwner_410d40)(
            reinterpret_cast<void*>(NFS_AT(bss_00919650))));
    if (mode != nullptr && At<int>(mode, 0xc) != 1) {
        allowed = 0;
    }
    if (::nfs::camera::CurrentDriveCameraState().primaryBlendActive != 0) {
        allowed = 0;
    }

    int shift = 0;
    void* const vehicle = Controls();
    unsigned char brake =
        At<unsigned char>(Slot<Get>(vehicle, 0x8)(vehicle), 0x21);
    while (queue->IsEmpty() == 0) {
        void* action;
        action = queue->GetAction();
        void* const behaviour = this;
        if (Slot<Accept>(behaviour, 0x30)(behaviour, &action) != 0) {
            const int kind = action != nullptr ? At<int>(action, 0x0) : 0;
            switch (kind) {
            case 1:
                TakeAction(&this->steeringNegative, action);
                break;
            case 2:
                TakeAction(&this->steeringPositive, action);
                break;
            case 5:
                TakeAction(&this->gas, action);
                break;
            case 6:
                TakeAction(&this->brake, action);
                break;
            case 7:
                if (running != 0) {
                    unsigned amount = 0;
                    if (action != nullptr &&
                        At<float>(action, 0x8) >
                            NFS_OBJ(sharedFloatZero)) {
                        amount = ReadWord(action, 0x8);
                    }
                    Slot<SetWord>(vehicle, 0x24)(vehicle, amount);
                }
                break;
            case 8:
                if (running != 0 && allowed != 0) {
                    void* const table = At<void*>(vehicle, 0u);
                    const unsigned char on =
                        At<Test*>(table, 0x10u)(vehicle);
                    At<SetByte*>(table, 0x28u)(vehicle, on == 0);
                    Slot<Plain>(player, 0x50)(player);
                }
                break;
            case 9:
                shift = 1;
                break;
            case 10:
                shift = -1;
                break;
            case 11:
                brake = action != nullptr &&
                                At<float>(action, 0x8) >
                                    NFS_OBJ(sharedFloatZero)
                            ? 1
                            : 0;
                break;
            case 12:
                if (running != 0) {
                    void* const current = fields->vehicleInterface;
                    if (Slot<Test>(current, 0x20)(current) == 0 && allowed != 0) {
                        void* found;
                        if (static_cast<::nfs::sim::RegisteredInterface*>(fields->owner)->FindAndPublishKey(
                            ::nfs::CodeAddress(0x00620250u), &found) != 0) {
                            Slot<SetWord>(found, 0x8)(found, 1);
                            ::nfs::camera::ResetCameraDirectors();
                        }
                    }
                }
                break;
            case 20:
                if (settings != nullptr) {
                    ::nfs::Named<StepMode>(&::nfs::frontend::StepMode_5a3850)(settings, 1);
                }
                break;
            case 23:
                TakeAction(&this->unk_324, action);
                break;
            case 24:
                if (fields->unk_328 > NFS_OBJ(sharedFloatZero)) {
                    fields->unk_328 = 0.0f;
                } else {
                    TakeAction(&this->unk_328, action);
                }
                break;
            default:
                break;
            }
        }
        queue->Advance();
    }

    unsigned char* const game = ReadGlobal<unsigned char*>(NFS_AT(bss_0091CF90));
    const unsigned flags = At<unsigned>(game, 0x12c);
    if ((((flags >> 3) & 1u) != 0 || ((flags >> 6) & 1u) != 0) &&
        At<unsigned char>(game, 0x142) == 0) {
        brake = 0;
    }
    if (running == 0) {
        return;
    }

    if (At<unsigned char>(Slot<Get>(vehicle, 0x8)(vehicle), 0x21) ==
            0 &&
        brake != 0) {
        EventAllocation event{this};
        platform::RunWithRuntimeCleanup(
            CreateBrakeEvent, ReleaseBrakeEvent, &event);
    }
    Slot<SetByte>(vehicle, 0x20)(vehicle, brake);

    volatile float steer = static_cast<long double>(fields->steeringPositive) -
                           fields->steeringNegative;
    const long double top = static_cast<long double>(
                                NFS_OBJ(sharedUnitAndBaseInterface, .unity)) -
                            NFS_OBJ(data_008F876C, .field_00);
    if (fields->gas > top) {
        fields->gas = 1.0f;
    }
    if (fields->gas < NFS_OBJ(data_008F876C, .field_00)) {
        fields->gas = 0.0f;
    }
    const long double floor = static_cast<long double>(
                                  NFS_OBJ(sharedUnitAndBaseInterface, .unity)) -
                              NFS_OBJ(data_008F876C, .field_00);
    if (floor < fields->brake) {
        fields->brake = 1.0f;
    }
    if (fields->brake < NFS_OBJ(data_008F876C, .field_00)) {
        fields->brake = 0.0f;
    }

    const unsigned gas = ReadWord(&this->gas, 0u);
    const unsigned stop = ReadWord(&this->brake, 0u);
    Slot<SetWord>(vehicle, 0x18)(vehicle, gas);
    Slot<SetWord>(vehicle, 0x1c)(vehicle, stop);
    ShiftBy(shift);
    ApplyDirectionAssist(gas, stop);
    ApplyBrakeAssist(gas, stop);
    if (fields->vehicleInterface != nullptr) {
        void* const state = Slot<Get>(vehicle, 0x8)(vehicle);
        if (!(At<float>(state, 0x1c) == NFS_OBJ(sharedFloatZero))) {
            Slot<SetWord>(vehicle, 0x1c)(vehicle, 0);
        }
    }
    const unsigned steerBits = ReadWord(const_cast<float*>(&steer), 0u);
    Slot<SetWord>(vehicle, 0x14)(vehicle, steerBits);
    Slot<SetWord>(vehicle, 0x30)(vehicle, fields->unk_310);
}

}  // namespace nfs::input
