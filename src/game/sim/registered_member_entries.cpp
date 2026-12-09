#include "core/original_data/shared/camera_support_tables.h"
#include "core/original_data/shared/registered_physics_dispatch.h"
#include "game/car/parts/draw_vehicle_interface_tables.h"
#include "game/input/devices/action_device_table.h"
#include "game/sim/registered_interface.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "game/car/original_data/objects.h"
#include "game/frontend/original_data/objects.h"
#include "game/message/original_data/objects.h"
#include "game/sim/original_data/objects.h"

#include "core/hook.h"

namespace nfs::sim {
template <unsigned Identity, unsigned TypeKey, auto TableAddress>
RegisteredInterface* NFS_THISCALL RegisteredInterface::InitializeRegisteredNative(
    void* storage, void* registry) {
    // The original captures S4 before either borrowed-link store.
    void* heldRegistry = registry;
    asm volatile("" : "+r"(heldRegistry) :: "memory");
    return InitializeRegistered(storage, heldRegistry, CodeAddress(TypeKey),
                                TableAddress.Address());
}

template <unsigned Identity, unsigned TypeKey>
unsigned NFS_THISCALL RegisteredInterface::FindRegisteredNative(void*, void**) {
    // Keep the original S4 cell live across lookup; the owner reads it late.
    asm volatile(
        "pushl %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "andl $-16,%%esp\n\t"
        "subl $4,%%esp\n\t"
        "leal 8(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "pushl " NFS_ASM_IMM(0) "\n\t"
        "pushl %%ecx\n\t"
        "call %P1\n\t"
        "movl %%ebp,%%esp\n\t"
        "popl %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t"
        ".cfi_restore 5\n\t"
        "ret $4"
        :: "i"(TypeKey), "i"(&FindAndPublishArgument));
}
}  // namespace nfs::sim

NFS_BIND_CODE(0x00468410, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x00468410u, 0x00402820u, NFS_COPY_LOCATION(registeredInterfaceBaseDispatch)>);
NFS_DIAGNOSTIC_CODE(0x00468410, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x00468410u, 0x00402820u, NFS_COPY_LOCATION(registeredInterfaceBaseDispatch)>);
NFS_BIND_CODE(0x005dadd0, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x005dadd0u,
    static_cast<unsigned>(nfs::sim::RegisteredInterface::Kind::EventObject), NFS_COPY_LOCATION(rdata_008A381C)>);
NFS_DIAGNOSTIC_CODE(0x005dadd0, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x005dadd0u,
    static_cast<unsigned>(nfs::sim::RegisteredInterface::Kind::EventObject), NFS_COPY_LOCATION(rdata_008A381C)>);
NFS_BIND_CODE(0x00621e30, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x00621e30u, 0x00621e10u, NFS_COPY_LOCATION(actionBindingInterfaceTable)>);
NFS_DIAGNOSTIC_CODE(0x00621e30, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x00621e30u, 0x00621e10u, NFS_COPY_LOCATION(actionBindingInterfaceTable)>);
NFS_BIND_CODE(0x006278a0, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x006278a0u, 0x00627880u, NFS_COPY_LOCATION(rdata_008A7A1C)>);
NFS_DIAGNOSTIC_CODE(0x006278a0, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x006278a0u, 0x00627880u, NFS_COPY_LOCATION(rdata_008A7A1C)>);
NFS_BIND_CODE(0x00667ce0, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x00667ce0u, 0x00620fe0u, NFS_COPY_LOCATION(sceneryObjectRegistrationDispatch)>);
NFS_DIAGNOSTIC_CODE(0x00667ce0, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x00667ce0u, 0x00620fe0u, NFS_COPY_LOCATION(sceneryObjectRegistrationDispatch)>);
NFS_BIND_CODE(0x00667d50, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x00667d50u, 0x00667d30u, NFS_COPY_LOCATION(vehiclePartDrawRegistrationDispatch)>);
NFS_DIAGNOSTIC_CODE(0x00667d50, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x00667d50u, 0x00667d30u, NFS_COPY_LOCATION(vehiclePartDrawRegistrationDispatch)>);
NFS_BIND_CODE(0x00667db0, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x00667db0u, 0x00404ff0u, NFS_COPY_LOCATION(vehicleDrawOwnerRegistrationDispatch)>);
NFS_DIAGNOSTIC_CODE(0x00667db0, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x00667db0u, 0x00404ff0u, NFS_COPY_LOCATION(vehicleDrawOwnerRegistrationDispatch)>);
NFS_BIND_CODE(0x00668110, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x00668110u,
    static_cast<unsigned>(nfs::sim::RegisteredInterface::Kind::PhysicsObject), NFS_COPY_LOCATION(physicsObjectRegistrationDispatch)>);
NFS_DIAGNOSTIC_CODE(0x00668110, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x00668110u,
    static_cast<unsigned>(nfs::sim::RegisteredInterface::Kind::PhysicsObject), NFS_COPY_LOCATION(physicsObjectRegistrationDispatch)>);
NFS_BIND_CODE(0x006683b0, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x006683b0u, 0x004039d0u, NFS_COPY_LOCATION(physicsObjectSecondaryDispatch)>);
NFS_DIAGNOSTIC_CODE(0x006683b0, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x006683b0u, 0x004039d0u, NFS_COPY_LOCATION(physicsObjectSecondaryDispatch)>);
NFS_BIND_CODE(0x0067e9f0, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x0067e9f0u, 0x004040e0u, NFS_COPY_LOCATION(vehicleIndexRegistrationDispatch)>);
NFS_DIAGNOSTIC_CODE(0x0067e9f0, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x0067e9f0u, 0x004040e0u, NFS_COPY_LOCATION(vehicleIndexRegistrationDispatch)>);
NFS_BIND_CODE(0x0068a780, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x0068a780u, 0x00403f90u, NFS_COPY_LOCATION(rdata_008AAE98)>);
NFS_DIAGNOSTIC_CODE(0x0068a780, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x0068a780u, 0x00403f90u, NFS_COPY_LOCATION(rdata_008AAE98)>);
NFS_BIND_CODE(0x0068a7e0, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x0068a7e0u, 0x00404010u, NFS_COPY_LOCATION(rdata_008AAE98, 0x44)>);
NFS_DIAGNOSTIC_CODE(0x0068a7e0, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x0068a7e0u, 0x00404010u, NFS_COPY_LOCATION(rdata_008AAE98, 0x44)>);
NFS_BIND_CODE(0x0068a850, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x0068a850u, 0x0068a830u, NFS_COPY_LOCATION(rdata_008AAE98, 0x74)>);
NFS_DIAGNOSTIC_CODE(0x0068a850, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x0068a850u, 0x0068a830u, NFS_COPY_LOCATION(rdata_008AAE98, 0x74)>);
NFS_BIND_CODE(0x0068a8c0, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x0068a8c0u, 0x0068a8a0u, NFS_COPY_LOCATION(rdata_008AAE98, 0x7c)>);
NFS_DIAGNOSTIC_CODE(0x0068a8c0, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x0068a8c0u, 0x0068a8a0u, NFS_COPY_LOCATION(rdata_008AAE98, 0x7c)>);
NFS_BIND_CODE(0x0068a930, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x0068a930u, 0x0068a910u, NFS_COPY_LOCATION(rdata_008AAE98, 0x84)>);
NFS_DIAGNOSTIC_CODE(0x0068a930, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x0068a930u, 0x0068a910u, NFS_COPY_LOCATION(rdata_008AAE98, 0x84)>);
NFS_BIND_CODE(0x0068a990, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x0068a990u, 0x00404020u, NFS_COPY_LOCATION(rdata_008AAE98, 0x98)>);
NFS_DIAGNOSTIC_CODE(0x0068a990, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x0068a990u, 0x00404020u, NFS_COPY_LOCATION(rdata_008AAE98, 0x98)>);
NFS_BIND_CODE(0x0068aa00, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x0068aa00u, 0x0068a9e0u, NFS_COPY_LOCATION(rdata_008AAE98, 0xd8)>);
NFS_DIAGNOSTIC_CODE(0x0068aa00, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x0068aa00u, 0x0068a9e0u, NFS_COPY_LOCATION(rdata_008AAE98, 0xd8)>);
NFS_BIND_CODE(0x0068aa60, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x0068aa60u, 0x00668390u, NFS_COPY_LOCATION(rdata_008AAE98, 0xe4)>);
NFS_DIAGNOSTIC_CODE(0x0068aa60, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x0068aa60u, 0x00668390u, NFS_COPY_LOCATION(rdata_008AAE98, 0xe4)>);
NFS_BIND_CODE(0x0068aac0, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x0068aac0u, 0x00404040u, NFS_COPY_LOCATION(rdata_008AAF88)>);
NFS_DIAGNOSTIC_CODE(0x0068aac0, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x0068aac0u, 0x00404040u, NFS_COPY_LOCATION(rdata_008AAF88)>);
NFS_BIND_CODE(0x0068ab20, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x0068ab20u, 0x00620250u, NFS_COPY_LOCATION(rdata_008AAF88, 0x78)>);
NFS_DIAGNOSTIC_CODE(0x0068ab20, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x0068ab20u, 0x00620250u, NFS_COPY_LOCATION(rdata_008AAF88, 0x78)>);
NFS_BIND_CODE(0x0068ab80, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x0068ab80u, 0x00404050u, NFS_COPY_LOCATION(rdata_008AAF88, 0x8c)>);
NFS_DIAGNOSTIC_CODE(0x0068ab80, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x0068ab80u, 0x00404050u, NFS_COPY_LOCATION(rdata_008AAF88, 0x8c)>);
NFS_BIND_CODE(0x0068abe0, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x0068abe0u, 0x004040d0u, NFS_COPY_LOCATION(rdata_008AAF88, 0xa4)>);
NFS_DIAGNOSTIC_CODE(0x0068abe0, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x0068abe0u, 0x004040d0u, NFS_COPY_LOCATION(rdata_008AAF88, 0xa4)>);
NFS_BIND_CODE(0x0068b220, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x0068b220u, 0x004039e0u, NFS_COPY_LOCATION(rdata_008AAF88, 0xb8)>);
NFS_DIAGNOSTIC_CODE(0x0068b220, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x0068b220u, 0x004039e0u, NFS_COPY_LOCATION(rdata_008AAF88, 0xb8)>);
NFS_BIND_CODE(0x0068b280, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x0068b280u, 0x00620c50u, NFS_COPY_LOCATION(rdata_008AAF88, 0xd8)>);
NFS_DIAGNOSTIC_CODE(0x0068b280, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x0068b280u, 0x00620c50u, NFS_COPY_LOCATION(rdata_008AAF88, 0xd8)>);
NFS_BIND_CODE(0x0068b700, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x0068b700u, 0x00405000u, NFS_COPY_LOCATION(rdata_008AAF88, 0x158)>);
NFS_DIAGNOSTIC_CODE(0x0068b700, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x0068b700u, 0x00405000u, NFS_COPY_LOCATION(rdata_008AAF88, 0x158)>);
NFS_BIND_CODE(0x0068b760, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x0068b760u, 0x00620fd0u, NFS_COPY_LOCATION(rdata_008AAF88, 0x17c)>);
NFS_DIAGNOSTIC_CODE(0x0068b760, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x0068b760u, 0x00620fd0u, NFS_COPY_LOCATION(rdata_008AAF88, 0x17c)>);
NFS_BIND_CODE(0x0068c9d0, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x0068c9d0u, 0x00604250u, NFS_COPY_LOCATION(rdata_008AB1C8)>);
NFS_DIAGNOSTIC_CODE(0x0068c9d0, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x0068c9d0u, 0x00604250u, NFS_COPY_LOCATION(rdata_008AB1C8)>);
NFS_BIND_CODE(0x0068ce10, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x0068ce10u, 0x00445650u, NFS_COPY_LOCATION(rdata_008AB1C8, 0x18)>);
NFS_DIAGNOSTIC_CODE(0x0068ce10, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x0068ce10u, 0x00445650u, NFS_COPY_LOCATION(rdata_008AB1C8, 0x18)>);
NFS_BIND_CODE(0x0068ce70, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x0068ce70u, 0x00620460u, NFS_COPY_LOCATION(rdata_008AB1C8, 0x50)>);
NFS_DIAGNOSTIC_CODE(0x0068ce70, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x0068ce70u, 0x00620460u, NFS_COPY_LOCATION(rdata_008AB1C8, 0x50)>);
NFS_BIND_CODE(0x006940a0, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x006940a0u, 0x00694080u, ::nfs::car::kSoundPrimaryListener>);
NFS_DIAGNOSTIC_CODE(0x006940a0, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x006940a0u, 0x00694080u, ::nfs::car::kSoundPrimaryListener>);
NFS_BIND_CODE(0x00694100, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x00694100u, 0x005dbd40u, ::nfs::car::kSoundSecondaryListener>);
NFS_DIAGNOSTIC_CODE(0x00694100, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x00694100u, 0x005dbd40u, ::nfs::car::kSoundSecondaryListener>);
NFS_BIND_CODE(0x006e8110, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x006e8110u,
    static_cast<unsigned>(nfs::sim::RegisteredInterface::Kind::OnlinePlayer), NFS_COPY_LOCATION(rdata_008B03CC)>);
NFS_DIAGNOSTIC_CODE(0x006e8110, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x006e8110u,
    static_cast<unsigned>(nfs::sim::RegisteredInterface::Kind::OnlinePlayer), NFS_COPY_LOCATION(rdata_008B03CC)>);
NFS_BIND_CODE(0x006f7cc0, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x006f7cc0u, 0x006200d0u, NFS_COPY_LOCATION(rdata_008B0798)>);
NFS_DIAGNOSTIC_CODE(0x006f7cc0, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x006f7cc0u, 0x006200d0u, NFS_COPY_LOCATION(rdata_008B0798)>);
NFS_BIND_CODE(0x006f7d50, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x006f7d50u, 0x00667bd0u, NFS_COPY_LOCATION(rdata_008B0798, 0x54)>);
NFS_DIAGNOSTIC_CODE(0x006f7d50, nfs::sim::RegisteredInterface::InitializeRegisteredNative<0x006f7d50u, 0x00667bd0u, NFS_COPY_LOCATION(rdata_008B0798, 0x54)>);

NFS_BIND_CODE(0x004b7b40, nfs::sim::RegisteredInterface::FindRegisteredNative<0x004b7b40u,
    static_cast<unsigned>(nfs::sim::RegisteredInterface::Kind::Countdown)>);
NFS_DIAGNOSTIC_CODE(0x004b7b40, nfs::sim::RegisteredInterface::FindRegisteredNative<0x004b7b40u,
    static_cast<unsigned>(nfs::sim::RegisteredInterface::Kind::Countdown)>);
NFS_BIND_CODE(0x005790e0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x005790e0u, 0x005650b0u>);
NFS_DIAGNOSTIC_CODE(0x005790e0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x005790e0u, 0x005650b0u>);
NFS_BIND_CODE(0x005e17c0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x005e17c0u, 0x004040e0u>);
NFS_DIAGNOSTIC_CODE(0x005e17c0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x005e17c0u, 0x004040e0u>);
NFS_BIND_CODE(0x005e1800, nfs::sim::RegisteredInterface::FindRegisteredNative<0x005e1800u, 0x00403850u>);
NFS_DIAGNOSTIC_CODE(0x005e1800, nfs::sim::RegisteredInterface::FindRegisteredNative<0x005e1800u, 0x00403850u>);
NFS_BIND_CODE(0x00609c20, nfs::sim::RegisteredInterface::FindRegisteredNative<0x00609c20u, 0x00604250u>);
NFS_DIAGNOSTIC_CODE(0x00609c20, nfs::sim::RegisteredInterface::FindRegisteredNative<0x00609c20u, 0x00604250u>);
NFS_BIND_CODE(0x00609c40, nfs::sim::RegisteredInterface::FindRegisteredNative<0x00609c40u, 0x00403770u>);
NFS_DIAGNOSTIC_CODE(0x00609c40, nfs::sim::RegisteredInterface::FindRegisteredNative<0x00609c40u, 0x00403770u>);
NFS_BIND_CODE(0x00629a70, nfs::sim::RegisteredInterface::FindRegisteredNative<0x00629a70u, 0x00620fd0u>);
NFS_DIAGNOSTIC_CODE(0x00629a70, nfs::sim::RegisteredInterface::FindRegisteredNative<0x00629a70u, 0x00620fd0u>);
NFS_BIND_CODE(0x00629b40, nfs::sim::RegisteredInterface::FindRegisteredNative<0x00629b40u, 0x00622540u>);
NFS_DIAGNOSTIC_CODE(0x00629b40, nfs::sim::RegisteredInterface::FindRegisteredNative<0x00629b40u, 0x00622540u>);
NFS_BIND_CODE(0x00629b60, nfs::sim::RegisteredInterface::FindRegisteredNative<0x00629b60u, 0x00620460u>);
NFS_DIAGNOSTIC_CODE(0x00629b60, nfs::sim::RegisteredInterface::FindRegisteredNative<0x00629b60u, 0x00620460u>);
NFS_BIND_CODE(0x00629ba0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x00629ba0u, 0x00565aa0u>);
NFS_DIAGNOSTIC_CODE(0x00629ba0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x00629ba0u, 0x00565aa0u>);
NFS_BIND_CODE(0x00629bc0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x00629bc0u, 0x00620250u>);
NFS_DIAGNOSTIC_CODE(0x00629bc0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x00629bc0u, 0x00620250u>);
NFS_BIND_CODE(0x00629be0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x00629be0u, 0x00565660u>);
NFS_DIAGNOSTIC_CODE(0x00629be0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x00629be0u, 0x00565660u>);
NFS_BIND_CODE(0x00629c00, nfs::sim::RegisteredInterface::FindRegisteredNative<0x00629c00u, 0x00620c50u>);
NFS_DIAGNOSTIC_CODE(0x00629c00, nfs::sim::RegisteredInterface::FindRegisteredNative<0x00629c00u, 0x00620c50u>);
NFS_BIND_CODE(0x00629c20, nfs::sim::RegisteredInterface::FindRegisteredNative<0x00629c20u, 0x006200d0u>);
NFS_DIAGNOSTIC_CODE(0x00629c20, nfs::sim::RegisteredInterface::FindRegisteredNative<0x00629c20u, 0x006200d0u>);
NFS_BIND_CODE(0x00629c40, nfs::sim::RegisteredInterface::FindRegisteredNative<0x00629c40u, 0x00620fe0u>);
NFS_DIAGNOSTIC_CODE(0x00629c40, nfs::sim::RegisteredInterface::FindRegisteredNative<0x00629c40u, 0x00620fe0u>);
NFS_BIND_CODE(0x0062a220, nfs::sim::RegisteredInterface::FindRegisteredNative<0x0062a220u, 0x006200e0u>);
NFS_DIAGNOSTIC_CODE(0x0062a220, nfs::sim::RegisteredInterface::FindRegisteredNative<0x0062a220u, 0x006200e0u>);
NFS_BIND_CODE(0x0066ecb0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x0066ecb0u, 0x00668400u>);
NFS_DIAGNOSTIC_CODE(0x0066ecb0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x0066ecb0u, 0x00668400u>);
NFS_BIND_CODE(0x0066ecd0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x0066ecd0u,
    static_cast<unsigned>(nfs::sim::RegisteredInterface::Kind::PhysicsObject)>);
NFS_DIAGNOSTIC_CODE(0x0066ecd0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x0066ecd0u,
    static_cast<unsigned>(nfs::sim::RegisteredInterface::Kind::PhysicsObject)>);
NFS_BIND_CODE(0x0066ed40, nfs::sim::RegisteredInterface::FindRegisteredNative<0x0066ed40u,
    static_cast<unsigned>(nfs::sim::RegisteredInterface::Kind::VehicleSimulationTransition)>);
NFS_DIAGNOSTIC_CODE(0x0066ed40, nfs::sim::RegisteredInterface::FindRegisteredNative<0x0066ed40u,
    static_cast<unsigned>(nfs::sim::RegisteredInterface::Kind::VehicleSimulationTransition)>);
NFS_BIND_CODE(0x0066ed60, nfs::sim::RegisteredInterface::FindRegisteredNative<0x0066ed60u, 0x00668390u>);
NFS_DIAGNOSTIC_CODE(0x0066ed60, nfs::sim::RegisteredInterface::FindRegisteredNative<0x0066ed60u, 0x00668390u>);
NFS_BIND_CODE(0x0066ed80, nfs::sim::RegisteredInterface::FindRegisteredNative<0x0066ed80u, 0x00667bd0u>);
NFS_DIAGNOSTIC_CODE(0x0066ed80, nfs::sim::RegisteredInterface::FindRegisteredNative<0x0066ed80u, 0x00667bd0u>);
NFS_BIND_CODE(0x0066edd0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x0066edd0u,
    static_cast<unsigned>(nfs::sim::RegisteredInterface::Kind::PlaceableScenery)>);
NFS_DIAGNOSTIC_CODE(0x0066edd0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x0066edd0u,
    static_cast<unsigned>(nfs::sim::RegisteredInterface::Kind::PlaceableScenery)>);
NFS_BIND_CODE(0x0066edf0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x0066edf0u, 0x00667d30u>);
NFS_DIAGNOSTIC_CODE(0x0066edf0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x0066edf0u, 0x00667d30u>);
NFS_BIND_CODE(0x00695810, nfs::sim::RegisteredInterface::FindRegisteredNative<0x00695810u, 0x0068a8a0u>);
NFS_DIAGNOSTIC_CODE(0x00695810, nfs::sim::RegisteredInterface::FindRegisteredNative<0x00695810u, 0x0068a8a0u>);
NFS_BIND_CODE(0x00695830, nfs::sim::RegisteredInterface::FindRegisteredNative<0x00695830u, 0x0068a830u>);
NFS_DIAGNOSTIC_CODE(0x00695830, nfs::sim::RegisteredInterface::FindRegisteredNative<0x00695830u, 0x0068a830u>);
NFS_BIND_CODE(0x00695850, nfs::sim::RegisteredInterface::FindRegisteredNative<0x00695850u, 0x0068cc70u>);
NFS_DIAGNOSTIC_CODE(0x00695850, nfs::sim::RegisteredInterface::FindRegisteredNative<0x00695850u, 0x0068cc70u>);
NFS_BIND_CODE(0x006958c0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006958c0u, 0x0068b7e0u>);
NFS_DIAGNOSTIC_CODE(0x006958c0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006958c0u, 0x0068b7e0u>);
NFS_BIND_CODE(0x006eb8f0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006eb8f0u, 0x006e8280u>);
NFS_DIAGNOSTIC_CODE(0x006eb8f0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006eb8f0u, 0x006e8280u>);
NFS_BIND_CODE(0x006eb930, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006eb930u, 0x00402830u>);
NFS_DIAGNOSTIC_CODE(0x006eb930, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006eb930u, 0x00402830u>);
NFS_BIND_CODE(0x006eb950, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006eb950u, 0x0068b7e0u>);
NFS_DIAGNOSTIC_CODE(0x006eb950, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006eb950u, 0x0068b7e0u>);
NFS_BIND_CODE(0x006eb9d0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006eb9d0u, 0x0068a9e0u>);
NFS_DIAGNOSTIC_CODE(0x006eb9d0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006eb9d0u, 0x0068a9e0u>);
NFS_BIND_CODE(0x006eb9f0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006eb9f0u, 0x0068a910u>);
NFS_DIAGNOSTIC_CODE(0x006eb9f0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006eb9f0u, 0x0068a910u>);
NFS_BIND_CODE(0x006eba10, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006eba10u, 0x00565120u>);
NFS_DIAGNOSTIC_CODE(0x006eba10, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006eba10u, 0x00565120u>);
NFS_BIND_CODE(0x006eba30, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006eba30u, 0x00565190u>);
NFS_DIAGNOSTIC_CODE(0x006eba30, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006eba30u, 0x00565190u>);
NFS_BIND_CODE(0x006eba50, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006eba50u, 0x00694080u>);
NFS_DIAGNOSTIC_CODE(0x006eba50, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006eba50u, 0x00694080u>);
NFS_BIND_CODE(0x006eba70, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006eba70u, 0x00565200u>);
NFS_DIAGNOSTIC_CODE(0x006eba70, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006eba70u, 0x00565200u>);
NFS_BIND_CODE(0x006eba90, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006eba90u, 0x005652e0u>);
NFS_DIAGNOSTIC_CODE(0x006eba90, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006eba90u, 0x005652e0u>);
NFS_BIND_CODE(0x006ebab0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006ebab0u, 0x00565350u>);
NFS_DIAGNOSTIC_CODE(0x006ebab0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006ebab0u, 0x00565350u>);
NFS_BIND_CODE(0x006ebad0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006ebad0u, 0x005653c0u>);
NFS_DIAGNOSTIC_CODE(0x006ebad0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006ebad0u, 0x005653c0u>);
NFS_BIND_CODE(0x006ebaf0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006ebaf0u, 0x00565430u>);
NFS_DIAGNOSTIC_CODE(0x006ebaf0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006ebaf0u, 0x00565430u>);
NFS_BIND_CODE(0x006ebb10, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006ebb10u, 0x005654a0u>);
NFS_DIAGNOSTIC_CODE(0x006ebb10, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006ebb10u, 0x005654a0u>);
NFS_BIND_CODE(0x006ebb30, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006ebb30u, 0x00565510u>);
NFS_DIAGNOSTIC_CODE(0x006ebb30, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006ebb30u, 0x00565510u>);
NFS_BIND_CODE(0x006ebb50, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006ebb50u, 0x00565580u>);
NFS_DIAGNOSTIC_CODE(0x006ebb50, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006ebb50u, 0x00565580u>);
NFS_BIND_CODE(0x006ebb70, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006ebb70u, 0x005655f0u>);
NFS_DIAGNOSTIC_CODE(0x006ebb70, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006ebb70u, 0x005655f0u>);
NFS_BIND_CODE(0x006ebb90, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006ebb90u, 0x005656d0u>);
NFS_DIAGNOSTIC_CODE(0x006ebb90, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006ebb90u, 0x005656d0u>);
NFS_BIND_CODE(0x006ebbb0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006ebbb0u, 0x00565740u>);
NFS_DIAGNOSTIC_CODE(0x006ebbb0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006ebbb0u, 0x00565740u>);
NFS_BIND_CODE(0x006ebbd0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006ebbd0u, 0x005657b0u>);
NFS_DIAGNOSTIC_CODE(0x006ebbd0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006ebbd0u, 0x005657b0u>);
NFS_BIND_CODE(0x006ebbf0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006ebbf0u, 0x00565880u>);
NFS_DIAGNOSTIC_CODE(0x006ebbf0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006ebbf0u, 0x00565880u>);
NFS_BIND_CODE(0x006ebc10, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006ebc10u, 0x005658f0u>);
NFS_DIAGNOSTIC_CODE(0x006ebc10, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006ebc10u, 0x005658f0u>);
NFS_BIND_CODE(0x006ebc30, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006ebc30u, 0x00565a30u>);
NFS_DIAGNOSTIC_CODE(0x006ebc30, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006ebc30u, 0x00565a30u>);
NFS_BIND_CODE(0x006ebc50, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006ebc50u, 0x00668440u>);
NFS_DIAGNOSTIC_CODE(0x006ebc50, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006ebc50u, 0x00668440u>);
NFS_BIND_CODE(0x006ebe40, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006ebe40u, 0x00621e10u>);
NFS_DIAGNOSTIC_CODE(0x006ebe40, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006ebe40u, 0x00621e10u>);
NFS_BIND_CODE(0x006ebe60, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006ebe60u, 0x00627880u>);
NFS_DIAGNOSTIC_CODE(0x006ebe60, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006ebe60u, 0x00627880u>);
NFS_BIND_CODE(0x006ebe80, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006ebe80u, 0x00620fe0u>);
NFS_DIAGNOSTIC_CODE(0x006ebe80, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006ebe80u, 0x00620fe0u>);
NFS_BIND_CODE(0x006ebea0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006ebea0u,
    static_cast<unsigned>(nfs::sim::RegisteredInterface::Kind::PlaceableScenery)>);
NFS_DIAGNOSTIC_CODE(0x006ebea0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x006ebea0u,
    static_cast<unsigned>(nfs::sim::RegisteredInterface::Kind::PlaceableScenery)>);
NFS_BIND_CODE(0x0073fde0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x0073fde0u, 0x00403f90u>);
NFS_DIAGNOSTIC_CODE(0x0073fde0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x0073fde0u, 0x00403f90u>);
NFS_BIND_CODE(0x0073fe00, nfs::sim::RegisteredInterface::FindRegisteredNative<0x0073fe00u, 0x00404020u>);
NFS_DIAGNOSTIC_CODE(0x0073fe00, nfs::sim::RegisteredInterface::FindRegisteredNative<0x0073fe00u, 0x00404020u>);
NFS_BIND_CODE(0x0073fe20, nfs::sim::RegisteredInterface::FindRegisteredNative<0x0073fe20u, 0x00404010u>);
NFS_DIAGNOSTIC_CODE(0x0073fe20, nfs::sim::RegisteredInterface::FindRegisteredNative<0x0073fe20u, 0x00404010u>);
NFS_BIND_CODE(0x0073fe60, nfs::sim::RegisteredInterface::FindRegisteredNative<0x0073fe60u, 0x00404040u>);
NFS_DIAGNOSTIC_CODE(0x0073fe60, nfs::sim::RegisteredInterface::FindRegisteredNative<0x0073fe60u, 0x00404040u>);
NFS_BIND_CODE(0x0073fe80, nfs::sim::RegisteredInterface::FindRegisteredNative<0x0073fe80u, 0x004039c0u>);
NFS_DIAGNOSTIC_CODE(0x0073fe80, nfs::sim::RegisteredInterface::FindRegisteredNative<0x0073fe80u, 0x004039c0u>);
NFS_BIND_CODE(0x0073fea0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x0073fea0u, 0x004040e0u>);
NFS_DIAGNOSTIC_CODE(0x0073fea0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x0073fea0u, 0x004040e0u>);
NFS_BIND_CODE(0x0073fec0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x0073fec0u, 0x00404040u>);
NFS_DIAGNOSTIC_CODE(0x0073fec0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x0073fec0u, 0x00404040u>);
NFS_BIND_CODE(0x0040e040, nfs::sim::RegisteredInterface::FindRegisteredNative<0x0040e040u, 0x004040e0u>);
NFS_DIAGNOSTIC_CODE(0x0040e040, nfs::sim::RegisteredInterface::FindRegisteredNative<0x0040e040u, 0x004040e0u>);
NFS_BIND_CODE(0x0040e540, nfs::sim::RegisteredInterface::FindRegisteredNative<0x0040e540u,
    static_cast<unsigned>(nfs::sim::RegisteredInterface::Kind::OnlinePlayer)>);
NFS_DIAGNOSTIC_CODE(0x0040e540, nfs::sim::RegisteredInterface::FindRegisteredNative<0x0040e540u,
    static_cast<unsigned>(nfs::sim::RegisteredInterface::Kind::OnlinePlayer)>);
NFS_BIND_CODE(0x0040e580, nfs::sim::RegisteredInterface::FindRegisteredNative<0x0040e580u, 0x00404030u>);
NFS_DIAGNOSTIC_CODE(0x0040e580, nfs::sim::RegisteredInterface::FindRegisteredNative<0x0040e580u, 0x00404030u>);
NFS_BIND_CODE(0x00448bc0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x00448bc0u, 0x00445660u>);
NFS_DIAGNOSTIC_CODE(0x00448bc0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x00448bc0u, 0x00445660u>);
NFS_BIND_CODE(0x00448be0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x00448be0u, 0x00445650u>);
NFS_DIAGNOSTIC_CODE(0x00448be0, nfs::sim::RegisteredInterface::FindRegisteredNative<0x00448be0u, 0x00445650u>);
