#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/ai/vehicles/aivehicle.h"
#include "game/ai/pursuit/aivehiclehelicopter.h"
#include "game/ai/pursuit/vehicle_update_interfaces.h"
#include "core/hook.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }
namespace nfs::ai {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
void* FindComponent(void* owner, unsigned key) {
    using Find = void* NFS_THISCALL(void*, unsigned);
    return Named<Find>(&stl::SortedFindValue8)(driver::Cell<void* volatile>(owner, 4), CodeAddress(key));
}
void StartVoiceClock(void* voice) {
    // Hold the table before Clock; fetch slot58 after its single outgoing FSTPS.
    asm volatile(
        "movl (%%esi), %%edi\n\tcall " NFS_ASM_CODE(7245280) "\n\t"
        "pushl %%ecx\n\tmovl %%esi, %%ecx\n\tfstps (%%esp)\n\tcall *0x58(%%edi)"
        : : "S"(voice) : "eax", "ecx", "edx", "edi", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
void NotifyActionStopped(void* listener) {
    // The result slot already exists during HashString. The listener table is
    // read after publishing the hash, while its null-name argument is pending.
    asm volatile(
        "pushl %%ecx\n\tmovl %%esp, %%edi\n\tpushl $0\n\t"
        "call " NFS_ASM_CODE(6079040) "\n\tmovl %%eax, (%%edi)\n\t"
        "movl (%%esi), %%edx\n\taddl $4, %%esp\n\tmovl %%esi, %%ecx\n\tcall *0x84(%%edx)"
        : : "S"(listener) : "eax", "ecx", "edx", "edi", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
}
void AIVehicle::ActivateComponents() {
    void* const vehicle = driver::VehicleAI(this);
    driver::TableOf<driver::ActivationBaseTable>(this).activate(this);
    void* const owner = driver::TableOf<driver::VehicleTable>(vehicle).owner(vehicle);
    void* const first = FindComponent(owner, 0x405000);
    if (first != nullptr) driver::TableOf<driver::ActivationComponentTable>(first).activate(first);
    void* const holder = driver::Cell<void* volatile>(this, 0x34);
    void* const voice = driver::TableOf<driver::ActivationOwnerTable>(holder).voice(holder);
    if (voice != nullptr) StartVoiceClock(voice);
    void* const second = FindComponent(driver::Cell<void* volatile>(this, 0x34), 0x4040d0);
    if (second != nullptr) {
        void* const inner = driver::TableOf<driver::VehicleTable>(second).owner(second);
        if (inner != nullptr) {
            void* const part = FindComponent(inner, 0x403700);
            if (part != nullptr) driver::TableOf<driver::ActivationPartTable>(part).spawn(part);
        }
    }
    void* const third = FindComponent(driver::Cell<void* volatile>(this, 0x34), 0x404060);
    if (third != nullptr) driver::TableOf<driver::ActivationComponentTable>(third).ready(third);
    driver::Cell<volatile unsigned char>(this, 0xb4) = 0;
}
void AIVehicle::DeactivateComponents() {
    void* const vehicle = driver::VehicleAI(this);
    if (FindComponent(driver::Cell<void* volatile>(this, 0x34), 0x404060) != nullptr)
        AIVehicleHelicopter::ClearActiveVehicle();
    void* const machine = driver::TableOf<driver::VehicleTable>(vehicle).state(vehicle);
    if (driver::TableOf<driver::StateTable>(machine).kind(machine) == 2)
        driver::TableOf<driver::VehicleTable>(vehicle).enterGround(vehicle);
    void* const owned = driver::Cell<void* volatile>(this, 0xb8);
    if (owned != nullptr) {
        driver::TableOf<driver::OwnedDriverTable>(owned).destroy(owned, 1);
        driver::Cell<void* volatile>(this, 0xb8) = nullptr;
    }
    driver::Cell<volatile unsigned>(this, 0xc4) = Global<volatile unsigned>(NFS_AT(sharedNullGameKey));
    void* const listener = driver::TableOf<driver::VehicleTable>(vehicle).state(vehicle);
    driver::TableOf<driver::ActivationListenerTable>(listener).stop(listener);
    void* const second = FindComponent(driver::Cell<void* volatile>(this, 0x34), 0x4038e0);
    if (second != nullptr) NotifyActionStopped(second);
}
void NFS_THISCALL AIVehicle_SetSpawned(void* self) {
    reinterpret_cast<AIVehicle*>(static_cast<unsigned char*>(self) - 0x4c)->ActivateComponents();
}
void NFS_THISCALL AIVehicle_UnSpawn(void* self) {
    reinterpret_cast<AIVehicle*>(static_cast<unsigned char*>(self) - 0x4c)->DeactivateComponents();
}
}
NFS_BIND_CODE(0x415d00, nfs::ai::AIVehicle_SetSpawned);
NFS_DIAGNOSTIC_CODE(0x415d00, nfs::ai::AIVehicle_SetSpawned);
NFS_BIND_CODE(0x415db0, nfs::ai::AIVehicle_UnSpawn);
NFS_DIAGNOSTIC_CODE(0x415db0, nfs::ai::AIVehicle_UnSpawn);
