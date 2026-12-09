#include "core/original_data/shared/camera_support_tables.h"
#include "game/sim/interface_index_storage.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/legacy/minimap.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/memory/runtime_memory.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/map/worldmap.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

using Add530f40PlayerFn = void* NFS_THISCALL(void* self);
using Add530f40MapFn = void NFS_THISCALL(void* self, unsigned* point);
using Add530f40AngleFn = int(unsigned a, unsigned b);
using Add530f40CtorFn = void* NFS_THISCALL(void* self, unsigned first,
                                           void* marker,
                                           const unsigned* mapped,
                                           const unsigned* kept, float angle,
                                           unsigned sixth);

void NFS_THISCALL AddPlayerCar_530f40(void* self) {
    auto* const worldmap = static_cast<::nfs::frontend::WorldMap*>(self);
    void* marker = nullptr;
    const char* const name = At<const char*>(self, 0x10);
    if (name != nullptr) {
        void* const package = ScreenPackageStack::FindCurrentPackage(static_cast<const char*>(name));
        if (package != nullptr) {
            void* const found = static_cast<FEPackage*>(package)->FindObjectByHash(0xdd9ef5ffu);
            if (found != nullptr && At<int>(found, 0x18) == 1) {
                marker = found;
            }
        }
    }
    void* const player = *Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset));
    void* const vehicle = Slot<Add530f40PlayerFn>(player, 0x4)(player);
    // The vectors are floats, but the original moves them as words (`mov`),
    // never through the coprocessor.
    unsigned position[2];
    unsigned heading[2];
    ::nfs::frontend::Minimap::ProjectVehicleVectors(position, heading, vehicle);
    unsigned kept[2];
    kept[0] = position[0];
    kept[1] = position[1];
    ::nfs::CodeAt<Add530f40MapFn>(0x00511d90u)(self, position);
    const int angle = static_cast<unsigned short>(
        ::nfs::CodeAt<Add530f40AngleFn>(0x0045ded0u)(heading[1], heading[0]));
    const long double wide =
        static_cast<long double>(angle) * NFS_OBJ(packedAngleDegreesPerUnit);
    volatile float rounded = static_cast<float>(wide);
    unsigned char* link = nullptr;
    void* const block = ::nfs::memory::runtime::Allocate(0x38u);
    if (block != nullptr) {
        unsigned char* const icon =
            static_cast<unsigned char*>(::nfs::CodeAt<Add530f40CtorFn>(0x0052f500u)(
                block, 1, marker, position, kept, rounded, 0));
        if (icon != nullptr) {
            link = icon + 0x4;
        }
    }
    unsigned char* const head = static_cast<unsigned char*>(self) + 0x154;
    unsigned char* const last = worldmap->field_158;
    At<unsigned char*>(last, 0x0) = link;
    At<unsigned char*>(head, 0x4) = link;
    At<unsigned char*>(link, 0x0) = head;
    At<unsigned char*>(link, 0x4) = last;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00530f40, nfs::frontend::AddPlayerCar_530f40);
NFS_DIAGNOSTIC_CODE(0x00530f40, nfs::frontend::AddPlayerCar_530f40);
