#include "game/car/physics/vehicle_registries.h"
#include "game/sim/interface_list_storage.h"
#include "game/camera/controllers/camera_registry_storage.h"
#include "game/array/original_data/impact_object_registry.h"
#include "game/audio/state/vehicle_sound_registries.h"
#include "game/audio/state/engine_sound_registries.h"
#include "game/ai/navigation/traffic_observer_registry.h"
#include "core/original_data/location.h"
#include "game/world/render/view_listener_registry.h"
#include "game/sim/smackable_physics_registry.h"
#include "game/array/original_data/objects.h"
#include "game/containers/policy_array.h"

#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::array {

// Native thiscall0 entries receive the registered subobject. Preserve the
// nullable owner adjustment; the shared Array operation removes every match.
template <class T>
void NFS_THISCALL __attribute__((force_align_arg_pointer))
Unregister(void* self) {
    Array* const container = [] {
        if constexpr (requires { T::Container(); }) {
            return T::Container();
        } else {
            return reinterpret_cast<Array*>(T::kContainer.Address());
        }
    }();
    const unsigned target =
        self != nullptr ? reinterpret_cast<unsigned>(
                              static_cast<unsigned char*>(self) - T::kOffset)
                        : 0u;
    container->RemoveValues(target);
}

// One traits type per list: where the list is and how far back the registered
// base sits from the object.
struct List_4257d0 {
    static constexpr auto kContainer = NFS_COPY_LOCATION(pursuitParticipantRegistry);
    static constexpr unsigned kOffset = 0x8u;
    static constexpr unsigned kErase = 0x0041ded0u;
};
struct List_425850 {
    static constexpr auto kContainer = NFS_COPY_LOCATION(roadBlockRegistry);
    static constexpr unsigned kOffset = 0x8u;
    static constexpr unsigned kErase = 0x0041df60u;
};
struct List_47bcd0 {
    static constexpr auto kContainer = ::nfs::camera::kCameraDirectorRegistry;
    static constexpr unsigned kOffset = 0x8u;
    static constexpr unsigned kErase = 0x00479390u;
};
struct List_47bd50 {
    static constexpr auto kContainer = NFS_COPY_LOCATION(bss_00911314);
    static constexpr unsigned kOffset = 0x8u;
    static constexpr unsigned kErase = 0x00479420u;
};
struct List_47bdd0 {
    static Array* Container() { return &::nfs::ai::TrafficObservers(); }
    static constexpr unsigned kOffset = 0x4u;
    static constexpr unsigned kErase = 0x004794b0u;
};
struct List_4c6fa0 {
    static Array* Container() { return &::nfs::audio::CarSoundConnectionRegistry(); }
    static constexpr unsigned kOffset = 0x11u;
    static constexpr unsigned kErase = 0x004c1600u;
};
struct List_4c7020 {
    static constexpr auto kContainer = NFS_COPY_LOCATION(bss_00913ED0);
    static constexpr unsigned kOffset = 0x11u;
    static constexpr unsigned kErase = 0x004c1690u;
};
struct List_4f24d0 {
    static Array* Container() { return &::nfs::audio::ProximitySoundSources(); }
    static constexpr unsigned kOffset = 0x4u;
    static constexpr unsigned kErase = 0x004eb3d0u;
};
struct List_5948b0 {
    static constexpr auto kContainer = NFS_COPY_LOCATION(loadReceiverRegistry);
    static constexpr unsigned kOffset = 0x8u;
    static constexpr unsigned kErase = 0x0058b9f0u;
};
struct List_67ae10 {
    static constexpr auto kContainer = NFS_COPY_LOCATION(impactObjectRegistry);
    static constexpr unsigned kOffset = 0x8u;
    static constexpr unsigned kErase = 0x00676770u;
};
struct List_67aec0 {
    static Array* Container() { return &::nfs::sim::SmackablePhysicsBindings(); }
    static constexpr unsigned kOffset = 0x8u;
    static constexpr unsigned kErase = 0x00676800u;
};
struct List_6b1450 {
    static constexpr auto kContainer = NFS_COPY_LOCATION(bss_0092D368);
    static constexpr unsigned kOffset = 0x8u;
    static constexpr unsigned kErase = 0x006a66b0u;
};
struct List_6b15d0 {
    static constexpr auto kContainer = NFS_COPY_LOCATION(worldModelRegistry);
    static constexpr unsigned kOffset = 0xcu;
    static constexpr unsigned kErase = 0x006a6860u;
};
struct List_7548e0 {
    static Array* Container() { return &::nfs::world::RenderViewListeners().descriptor; }
    static constexpr unsigned kOffset = 0x11u;
    static constexpr unsigned kErase = 0x0074cec0u;
};

}  // namespace nfs::array

NFS_BIND_CODE(0x004257d0, nfs::array::Unregister<nfs::array::List_4257d0>);
NFS_DIAGNOSTIC_CODE(0x004257d0, nfs::array::Unregister<nfs::array::List_4257d0>);
NFS_BIND_CODE(0x00425850, nfs::array::Unregister<nfs::array::List_425850>);
NFS_DIAGNOSTIC_CODE(0x00425850, nfs::array::Unregister<nfs::array::List_425850>);
NFS_BIND_CODE(0x0047bcd0, nfs::array::Unregister<nfs::array::List_47bcd0>);
NFS_DIAGNOSTIC_CODE(0x0047bcd0, nfs::array::Unregister<nfs::array::List_47bcd0>);
NFS_BIND_CODE(0x0047bd50, nfs::array::Unregister<nfs::array::List_47bd50>);
NFS_DIAGNOSTIC_CODE(0x0047bd50, nfs::array::Unregister<nfs::array::List_47bd50>);
NFS_BIND_CODE(0x0047bdd0, nfs::array::Unregister<nfs::array::List_47bdd0>);
NFS_DIAGNOSTIC_CODE(0x0047bdd0, nfs::array::Unregister<nfs::array::List_47bdd0>);
NFS_BIND_CODE(0x004c6fa0, nfs::array::Unregister<nfs::array::List_4c6fa0>);
NFS_DIAGNOSTIC_CODE(0x004c6fa0, nfs::array::Unregister<nfs::array::List_4c6fa0>);
NFS_BIND_CODE(0x004c7020, nfs::array::Unregister<nfs::array::List_4c7020>);
NFS_DIAGNOSTIC_CODE(0x004c7020, nfs::array::Unregister<nfs::array::List_4c7020>);
NFS_BIND_CODE(0x004f24d0, nfs::array::Unregister<nfs::array::List_4f24d0>);
NFS_DIAGNOSTIC_CODE(0x004f24d0, nfs::array::Unregister<nfs::array::List_4f24d0>);
NFS_BIND_CODE(0x005948b0, nfs::array::Unregister<nfs::array::List_5948b0>);
NFS_DIAGNOSTIC_CODE(0x005948b0, nfs::array::Unregister<nfs::array::List_5948b0>);
NFS_BIND_CODE(0x0067ae10, nfs::array::Unregister<nfs::array::List_67ae10>);
NFS_DIAGNOSTIC_CODE(0x0067ae10, nfs::array::Unregister<nfs::array::List_67ae10>);
NFS_BIND_CODE(0x0067aec0, nfs::array::Unregister<nfs::array::List_67aec0>);
NFS_DIAGNOSTIC_CODE(0x0067aec0, nfs::array::Unregister<nfs::array::List_67aec0>);
NFS_BIND_CODE(0x006b1450, nfs::array::Unregister<nfs::array::List_6b1450>);
NFS_DIAGNOSTIC_CODE(0x006b1450, nfs::array::Unregister<nfs::array::List_6b1450>);
NFS_BIND_CODE(0x006b15d0, nfs::array::Unregister<nfs::array::List_6b15d0>);
NFS_DIAGNOSTIC_CODE(0x006b15d0, nfs::array::Unregister<nfs::array::List_6b15d0>);
NFS_BIND_CODE(0x007548e0, nfs::array::Unregister<nfs::array::List_7548e0>);
NFS_DIAGNOSTIC_CODE(0x007548e0, nfs::array::Unregister<nfs::array::List_7548e0>);

// Bare-jmp thunks onto instantiations above: same body, new address. The
// first three were carried by address in msvc/tiny5.cpp until the far end
// became ours.
NFS_BIND_CODE(0x0042d380, nfs::array::Unregister<nfs::array::List_4257d0>);
NFS_DIAGNOSTIC_CODE(0x0042d380, nfs::array::Unregister<nfs::array::List_4257d0>);
NFS_BIND_CODE(0x0042d390, nfs::array::Unregister<nfs::array::List_425850>);
NFS_DIAGNOSTIC_CODE(0x0042d390, nfs::array::Unregister<nfs::array::List_425850>);
NFS_BIND_CODE(0x00480ae0, nfs::array::Unregister<nfs::array::List_47bcd0>);
NFS_DIAGNOSTIC_CODE(0x00480ae0, nfs::array::Unregister<nfs::array::List_47bcd0>);
NFS_BIND_CODE(0x00480af0, nfs::array::Unregister<nfs::array::List_47bd50>);
NFS_DIAGNOSTIC_CODE(0x00480af0, nfs::array::Unregister<nfs::array::List_47bd50>);
NFS_BIND_CODE(0x00480b00, nfs::array::Unregister<nfs::array::List_47bdd0>);
NFS_DIAGNOSTIC_CODE(0x00480b00, nfs::array::Unregister<nfs::array::List_47bdd0>);
NFS_BIND_CODE(0x004c96d0, nfs::array::Unregister<nfs::array::List_4c6fa0>);
NFS_DIAGNOSTIC_CODE(0x004c96d0, nfs::array::Unregister<nfs::array::List_4c6fa0>);
NFS_BIND_CODE(0x004c9750, nfs::array::Unregister<nfs::array::List_4c7020>);
NFS_DIAGNOSTIC_CODE(0x004c9750, nfs::array::Unregister<nfs::array::List_4c7020>);
NFS_BIND_CODE(0x004f4740, nfs::array::Unregister<nfs::array::List_4f24d0>);
NFS_DIAGNOSTIC_CODE(0x004f4740, nfs::array::Unregister<nfs::array::List_4f24d0>);
NFS_BIND_CODE(0x0059c8f0, nfs::array::Unregister<nfs::array::List_5948b0>);
NFS_DIAGNOSTIC_CODE(0x0059c8f0, nfs::array::Unregister<nfs::array::List_5948b0>);
NFS_BIND_CODE(0x0067dc60, nfs::array::Unregister<nfs::array::List_67ae10>);
NFS_DIAGNOSTIC_CODE(0x0067dc60, nfs::array::Unregister<nfs::array::List_67ae10>);
NFS_BIND_CODE(0x0067dcd0, nfs::array::Unregister<nfs::array::List_67aec0>);
NFS_DIAGNOSTIC_CODE(0x0067dcd0, nfs::array::Unregister<nfs::array::List_67aec0>);
NFS_BIND_CODE(0x006b4f60, nfs::array::Unregister<nfs::array::List_6b1450>);
NFS_DIAGNOSTIC_CODE(0x006b4f60, nfs::array::Unregister<nfs::array::List_6b1450>);
NFS_BIND_CODE(0x006b4f90, nfs::array::Unregister<nfs::array::List_6b15d0>);
NFS_DIAGNOSTIC_CODE(0x006b4f90, nfs::array::Unregister<nfs::array::List_6b15d0>);
NFS_BIND_CODE(0x00758a00, nfs::array::Unregister<nfs::array::List_7548e0>);
NFS_DIAGNOSTIC_CODE(0x00758a00, nfs::array::Unregister<nfs::array::List_7548e0>);
