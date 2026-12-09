#pragma once

#include <cstddef>
#include "core/original_data/copy.h"

namespace nfs::copy {

struct CopManagerActivityLabel {
    float factor;
    char name[13];
    unsigned char unk_11[3];
};

// Full storage and the separate comparison address points. The dispatch
// entries are heterogeneous, so they retain their physical code relocations.
struct PursuitInterfaceTable {
    NfsCodePtr slots[81];
    unsigned char unk_144[4];
};

struct RegisteredAiInterfaceTables {
    NfsCodePtr roadBlock[23];
    NfsCodePtr vehicleCache[4];
    NfsCodePtr pursuitCause[3];
    // 0x0042E52D publishes this address point; the class name is unproven.
    NfsCodePtr auxiliaryInterface[6];
};

static_assert(sizeof(CopManagerActivityLabel) == 0x14);
static_assert(offsetof(CopManagerActivityLabel, name) == 4);
static_assert(sizeof(PursuitInterfaceTable) == 0x148);
static_assert(sizeof(RegisteredAiInterfaceTables) == 0x90);
static_assert(offsetof(RegisteredAiInterfaceTables, vehicleCache) == 0x5c);
static_assert(offsetof(RegisteredAiInterfaceTables, pursuitCause) == 0x6c);
static_assert(offsetof(RegisteredAiInterfaceTables, auxiliaryInterface) == 0x78);

extern NFS_COPY_READONLY CopManagerActivityLabel copManagerActivityLabel __asm__("copManagerActivityLabel");
extern NFS_COPY_READONLY PursuitInterfaceTable pursuitInterfaceTable __asm__("pursuitInterfaceTable");
extern NFS_COPY_READONLY RegisteredAiInterfaceTables registeredAiInterfaceTables __asm__("registeredAiInterfaceTables");

namespace raw {
extern unsigned char copManagerActivityLabel[] __asm__("copManagerActivityLabel");
extern unsigned char pursuitInterfaceTable[] __asm__("pursuitInterfaceTable");
extern unsigned char registeredAiInterfaceTables[] __asm__("registeredAiInterfaceTables");
}

namespace at {
inline constexpr unsigned copManagerActivityLabel = 0x00891660u;
inline constexpr unsigned pursuitInterfaceTable = 0x008916d8u;
inline constexpr unsigned registeredAiInterfaceTables = 0x00891820u;
}

}  // namespace nfs::copy
