#include "game/audio/legacy/cstate_base.h"
#include "game/sim/world.h"
#include "game/audio/state/player_car_sound_state_detail.h"
#include "platform/runtime_cleanup.h"
namespace nfs::audio {
using namespace playerstatedetail;
namespace {
// Native4F2EE1..2EF5 retains both zero words across GetCollectionKey.
// The collection key completes the same three-word BindByKey packet.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void BindVehicle(attrib::CollectionHandle* instance, void* car) {
    asm volatile("mov %[instance],%%esi\n\tmov %[car],%%ecx\n\t"
                 "push $0\n\tpush $0\n\tadd $0x200,%%ecx\n\tcall %P[key]\n\t"
                 "push %%eax\n\tmov %%esi,%%ecx\n\tcall " NFS_ASM_CODE(5131936)
        : : [instance] "m"(instance), [car] "m"(car), [key] "i"(&attrib::HandleGetCollectionKey)
        : "eax", "ecx", "edx", "esi", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
// Native4F2FA0 captures the state table, then publishes flags before the
// indirect target read at4F2FA7. The target consumes this one word (RET4).
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void OpenState(void* state, unsigned flags) {
    asm volatile("mov %[state],%%esi\n\tmov %[flags],%%edx\n\t"
                 "mov (%%esi),%%eax\n\tpush %%edx\n\tmov %%esi,%%ecx\n\tcall *4(%%eax)"
        : : [state] "m"(state), [flags] "m"(flags)
        : "eax", "ecx", "edx", "esi", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
struct VehicleProbe {
    attrib::CollectionHandle instance;
    bool live;
    bool found;
};
void ReleaseVehicle(void* payload) {
    auto& probe = *static_cast<VehicleProbe*>(payload);
    if (probe.live) {
        probe.live = false;
        attrib::HandleRelease(&probe.instance);
    }
}
void ReadVehicleFlag(void* payload) {
    auto& probe = *static_cast<VehicleProbe*>(payload);
    void* value = attrib::GetValuePtr(&probe.instance, 0xeacb7696u, 0);
    if (value == nullptr) value = attrib::DefaultValuePtr(1);
    bool found = *static_cast<volatile unsigned char*>(value) != 0;
    // Native holds BL across Release; the pointed-to byte is not read again.
    asm volatile("" : "+r"(found) : : "memory");
    // Native clears credit0 before the explicit normal release call.
    ReleaseVehicle(payload);
    probe.found = found;
}
unsigned StateCount() { return ::nfs::sim::SimulationWorld::UserMode() == 1u ? 2u : 1u; }
}
unsigned PlayerCarSoundStateManager::SelectStateFlags() {
    const unsigned initialCount = PlayerCount();
    unsigned array = PlayerArray();
    unsigned cursor = array;
    unsigned end = array + initialCount * 4u;
    bool found = false;
    while (cursor != end) {
        if (found) break;
        void* const car = reinterpret_cast<void*>(GlobalWord(cursor));
        if (Word(car, 0x228) == 0) {
            VehicleProbe probe;
            probe.live = false;
            BindVehicle(&probe.instance, car);
            probe.live = true;
            platform::RunWithRuntimeCleanup(ReadVehicleFlag, ReleaseVehicle, &probe);
            found = probe.found;
            // Only this callback path reloads the array base in native4F2F38.
            array = PlayerArray();
        }
        cursor += 4u;
        end = array + PlayerCount() * 4u;
    }
    *reinterpret_cast<volatile unsigned char*>(NFS_AT_INT(bss_009142E4)) = found ? 1 : 0;
    return found ? 0xd3bfcu : 0x53bfcu;
}
void PlayerCarSoundStateManager::CreatePlayerStates(unsigned flags) {
    // GetUserMode is called once before the loop and freshly after each state.
    for (unsigned round = 0; round < StateCount(); ++round) {
        void* const state = CSTATEMGR_Base_CreateState(this, 0, flags);
        OpenState(state, flags);
        for (unsigned bit = 0; bit != 32; ++bit) {
            if (((1u << bit) & 0x100u) != 0) CSTATE_Base::AddControl(static_cast<CSTATE_Base*>(state), static_cast<int>(bit));
        }
    }
}
void PlayerCarSoundStateManager::EnterWorld() {
    CreatePlayerStates(SelectStateFlags());
    static_cast<volatile PlayerCarSoundStateManager*>(this)->enteredWorld = 1;
}
}
