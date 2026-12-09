#include "game/sim/interface_registry.h"
#include "game/world/roads/trackpathmanager.h"
#include "game/sim/player/local_player.h"

#include <cstring>
#include "core/original_data/shared/objects.h"

namespace nfs::sim {
namespace {
template<class T> volatile T& At(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(object) + offset);
}
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(At<void*>(object, 0), offset);
}
using Position = const float* NFS_THISCALL(void*);
using FindZone = void* NFS_THISCALL(void*, const float*, unsigned, unsigned);
using Localize = const char*(unsigned);
using ShowNotice = void NFS_THISCALL(void*, const char*, unsigned, unsigned,
                                    unsigned, unsigned, unsigned);
}  // namespace

void LocalPlayer::UpdateZoneNotice() {
    void* const owner = Interface(0x2c);
    const float* const position = Slot<Position>(owner, 0x10)(owner);
    // The zone manager uses render coordinates. Z remains a raw word;
    // X and Y pass through x87 before their float stores.
    const volatile long double x = position[0];
    unsigned z;
    std::memcpy(&z, &position[2], sizeof(z));
    const volatile long double negativeX = -x;
    const volatile long double y = position[1];
    float point[3];
    point[1] = negativeX;
    std::memcpy(&point[0], &z, sizeof(z));
    point[2] = y;
    void* const found = CodeAt<FindZone>(0x00727480u)(
        &::nfs::world::TrackPathManager::Get(), point, 0xbu, 0u);
    const unsigned name = found == nullptr ? 0u : At<unsigned>(found, 0x30);
    if (name == zoneNameHash) return;
    void* const currentHud = hud;
    if (currentHud != nullptr) {
        void* const notice = static_cast<InterfaceRegistry*>(At<void*>(currentHud, 4))->Find(
            CodeAddress(0x005650b0u));
        if (notice != nullptr && name != 0u) {
            const char* const text = CodeAt<Localize>(0x0056bc60u)(name);
            Slot<ShowNotice>(notice, 4)(notice, text, 0u, 0xa19bb14cu, 0u, 0u, 1u);
        }
    }
    zoneNameHash = name;
}
}  // namespace nfs::sim
