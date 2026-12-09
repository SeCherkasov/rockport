#include "core/field.h"
#include "game/world/roads/trackpathmanager.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
void* NFS_THISCALL TrackPathManager_FindZone(void* self, const float* point, int kind, void* cursor);
}  // namespace nfs::world



// AmIinATunnelSlow, zWorld.obj.

// zWorld.obj: whether a car is under a tunnel or overpass zone.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x0074B000, 267 bytes. AmIinATunnelSlow. The first entry of the list +0x44
// of the object (first stack word), taken 4 bytes back, gives through slot
// 0x10 a body; without one the answer is 0. Its X and Z (+0x20, +0x24) are
// looked up among the zones of [0x009AA540] (0x00727480): a type 3 zone
// whose +0x14 lies above the body's +0x28 makes the answer 1. With the
// second word set, a zone of type 4, 5 or 7 above it (tried in that order,
// the first found above wins) adds 2. Cdecl, plain `ret`.
using Tunnel74b000BodyFn = void* NFS_THISCALL(void* self);
using Tunnel74b000FindFn = void* NFS_THISCALL(void* self, const float* point,
                                              int type, void* after);

int AmIinATunnelSlow_74b000(void* object, int deep) {
    unsigned char* const at = static_cast<unsigned char*>(object);
    const unsigned first = At<unsigned>(at, 0x44);
    if (first == reinterpret_cast<unsigned>(at + 0x44) || first == 0) {
        return 0;
    }
    void* const owner = reinterpret_cast<void*>(first - 4);
    if (owner == nullptr) {
        return 0;
    }
    void* const body = Slot<Tunnel74b000BodyFn>(owner, 0x10)(owner);
    if (body == nullptr) {
        return 0;
    }
    float point[2];
    point[0] = At<float>(body, 0x20);
    point[1] = At<float>(body, 0x24);
    const float height = At<float>(body, 0x28);
    void* const paths = &::nfs::world::TrackPathManager::Get();
    int answer = 0;
    void* const zone = ::nfs::Named<Tunnel74b000FindFn>(&::nfs::world::TrackPathManager_FindZone)(
        paths, point, 3, nullptr);
    if (zone != nullptr && At<float>(zone, 0x14) > height) {
        answer = 1;
    }
    if (deep == 0) {
        return answer;
    }
    const auto above = [&](int type) {
        void* const found = ::nfs::Named<Tunnel74b000FindFn>(&::nfs::world::TrackPathManager_FindZone)(
            paths, point, type, nullptr);
        return found != nullptr && At<float>(found, 0x14) > height;
    };
    if (above(4) || above(5) || above(7)) {
        return answer + 2;
    }
    return answer;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0074b000, nfs::world::AmIinATunnelSlow_74b000);
NFS_DIAGNOSTIC_CODE(0x0074b000, nfs::world::AmIinATunnelSlow_74b000);
