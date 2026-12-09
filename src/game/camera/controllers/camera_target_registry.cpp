#include "game/camera/controllers/camera_registry_storage.h"
#include "game/sim/interface_index_storage.h"
#include "game/camera/controllers/camera_registry.h"
#include "game/camera/controllers/cameraai_director.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::camera {
namespace {
using Word = unsigned __attribute__((may_alias, aligned(1)));
unsigned ReadWord(unsigned address) {
    return *reinterpret_cast<const volatile Word*>(address);
}
unsigned DirectorBase() { return ReadWord(::nfs::camera::CameraDirectorRegistryDataAddress()); }
unsigned DirectorCount() { return ReadWord(::nfs::camera::CameraDirectorRegistryCountAddress()); }
unsigned VehicleBase() { return ReadWord(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset)); }
unsigned VehicleCount() { return ReadWord(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)); }
unsigned End(unsigned base, unsigned count) { return base + count * 4u; }

// Borrowed callback faces, not complete object or allocation layouts.
struct TargetOwner;
struct TargetOwnerTable {
    unsigned char unknown00[0x70];
    unsigned NFS_THISCALL (* volatile key)(TargetOwner*);
};
struct __attribute__((may_alias)) TargetOwner {
    const TargetOwnerTable* volatile callbacks;
};
struct RegistryVehicle;
struct RegistryVehicleTable {
    unsigned char unknown00[4];
    TargetOwner* NFS_THISCALL (* volatile owner)(RegistryVehicle*);
    unsigned char unknown08[0x24];
    unsigned NFS_THISCALL (* volatile slot)(RegistryVehicle*);
};
struct __attribute__((may_alias)) RegistryVehicle {
    const RegistryVehicleTable* volatile callbacks;
};
static_assert(offsetof(TargetOwnerTable, key) == 0x70);
static_assert(offsetof(RegistryVehicleTable, owner) == 4);
static_assert(offsetof(RegistryVehicleTable, slot) == 0x2c);

bool HasTarget(RegistryVehicle* vehicle, const volatile int& actualKey) {
    TargetOwner* const owner = vehicle->callbacks->owner(vehicle);
    if (owner == nullptr) return false;
    const unsigned key = owner->callbacks->key(owner);
    // Native compares the original formal only after the owner's callback.
    return key == static_cast<unsigned>(actualKey);
}
} // namespace

__attribute__((noipa, force_align_arg_pointer))
CameraAI_Director* CameraRegistry::FindForTargetIncoming(
    const volatile int& actualKey, volatile unsigned& actualDirector) {
    const unsigned initialCount = DirectorCount();
    unsigned directorCursor = DirectorBase();
    if (directorCursor == End(directorCursor, initialCount)) return nullptr;

    // Native carries this base between outer iterations. It reloads it after
    // a mismatching vehicle callback or an unsuccessful owner/key match.
    unsigned vehicleBase = VehicleBase();
    do {
        auto* const director = reinterpret_cast<CameraAI_Director*>(ReadWord(directorCursor));
        const unsigned vehicleCount = VehicleCount();
        const unsigned slot = static_cast<unsigned>(director->slot);
        actualDirector = reinterpret_cast<unsigned>(director);
        unsigned vehicleCursor = vehicleBase;
        if (vehicleCursor != End(vehicleBase, vehicleCount)) {
            do {
                auto* const vehicle = reinterpret_cast<RegistryVehicle*>(ReadWord(vehicleCursor));
                if (vehicle->callbacks->slot(vehicle) == slot) {
                    if (HasTarget(vehicle, actualKey)) {
                        // Callbacks may rewrite the native saved-director home.
                        return reinterpret_cast<CameraAI_Director*>(actualDirector);
                    }
                    vehicleBase = VehicleBase();
                    break;
                }
                vehicleBase = VehicleBase();
                const unsigned count = VehicleCount();
                vehicleCursor += 4u;
                if (vehicleCursor == End(vehicleBase, count)) break;
            } while (true);
        }
        const unsigned base = DirectorBase();
        const unsigned count = DirectorCount();
        directorCursor += 4u;
        if (directorCursor == End(base, count)) return nullptr;
    } while (true);
}

CameraAI_Director* CameraRegistry::FindForTarget(int key) {
    volatile int actualKey = key;
    volatile unsigned actualDirector;
    return FindForTargetIncoming(actualKey, actualDirector);
}

__attribute__((naked, noipa))
CameraAI_Director* CameraRegistry::FindForTargetEntry(int) {
    // Native's PUSH ECX supplies the saved director at original E-4. Reserve
    // that exact home before establishing a separate EBP/CFA anchor.
    asm volatile(
        "subl $4,%%esp\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-12\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "leal 4(%%ebp),%%edx\n\tleal 12(%%ebp),%%eax\n\t"
        "pushl %%edx\n\tpushl %%eax\n\tcall %c[body]\n\taddl $8,%%esp\n\t"
        "popl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,8\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&CameraRegistry::FindForTargetIncoming) : "memory");
}
} // namespace nfs::camera

NFS_BIND_CODE(0x00471a70, nfs::camera::CameraRegistry::FindForTargetEntry);
NFS_DIAGNOSTIC_CODE(0x00471a70, nfs::camera::CameraRegistry::FindForTargetEntry);
