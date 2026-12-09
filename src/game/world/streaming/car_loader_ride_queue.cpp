#include "game/world/streaming/carloader.h"
#include "platform/debug_break.h"
#include "game/world/legacy/loadedrideinfo.h"
#include "game/frontend/legacy/rideinfo.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"
#include <cstdlib>

namespace nfs::str {
int Format(char* destination, const char* format, ...);
using FormatFn = int (char* destination, const char* format, ...);
}
namespace nfs::file { int Exists(const char* path); }
namespace nfs::world {
namespace {
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using Exists75c6c0Fn = int(const char* path);
// Retain the established 75BB40 thiscall2 packet, including its integer flag.
using Allocate75c6c0Fn = void* NFS_THISCALL(void* self, void* ride, int fresh);
}

// Both fixed buffers live for the whole request. The freshness decision is
// captured before formatting or any provider callback, as at the native seat.
struct CarLoader::RideQueueRequest {
    explicit RideQueueRequest(frontend::RideInfo* source)
        : ride(source), fresh(source->field_308 == 0 ? 1 : 0) {}
    frontend::RideInfo* ride;
    int fresh;
    char path[0x80];
    char carName[110];
    void* link;
};

void CarLoader::CheckRideTexturePath(RideQueueRequest& request) {
    auto* const ride = request.ride;
    auto& path = request.path;
    auto& carName = request.carName;
    // 75C6FC formats CARS\\%s\\TEXTURES.BIN: eighteen literal bytes and
    // the terminator leave 109 bytes for the table's car name.
    const char* const sourceName = reinterpret_cast<const char*>(
        ride->field_0 * 0xd0u + NFS_OBJ(bss_009B09D8));
    unsigned nameLength = 0;
    for (;;) {
        if (nameLength == sizeof(carName)) {
            std::abort();
        }
        const char value = sourceName[nameLength];
        carName[nameLength++] = value;
        if (value == '\0') {
            break;
        }
    }
    ::nfs::Named<::nfs::str::FormatFn>(&::nfs::str::Format)(
        path, reinterpret_cast<const char*>(NFS_AT(rdata_008B5208)),
        carName);
    if (::nfs::Named<Exists75c6c0Fn>(&::nfs::file::Exists)(path) == 0) {
        ::nfs::platform::BreakIntoDebugger();
    }
}

void CarLoader::AllocateRideQueueRecord(RideQueueRequest& request) {
    void* const self = this;
    auto* const ride = request.ride;
    const int fresh = request.fresh;
    void* const link =
        ::nfs::CodeAt<Allocate75c6c0Fn>(0x0075bb40u)(self, ride, fresh);
    if (link == nullptr) {
        std::abort();
    }
    request.link = link;
}

int CarLoader::PublishRideQueueRecord(RideQueueRequest& request) {
    auto* const carloader = this;
    void* const link = request.link;
    const int fresh = request.fresh;
    void* const next = static_cast<::nfs::world::LoadedRideInfo*>(link)->next;
    void* const prev = static_cast<::nfs::world::LoadedRideInfo*>(link)->previous;
    static_cast<::nfs::world::LoadedRideInfo*>(link)->fresh = static_cast<unsigned>(fresh);
    static_cast<::nfs::world::LoadedRideInfo*>(link)->field_10 = 0;
    At<void*>(prev, 0x0u) = next;
    At<void*>(next, 0x4u) = prev;
    void* const tail = carloader->field_5c;
    void* const head = &carloader->field_58;
    At<void*>(tail, 0x0u) = link;
    carloader->field_5c = link;
    static_cast<::nfs::world::LoadedRideInfo*>(link)->previous = tail;
    static_cast<::nfs::world::LoadedRideInfo*>(link)->next = head;
    return static_cast<int>(static_cast<::nfs::world::LoadedRideInfo*>(link)->serial);
}

// 0x0075C6C0: thiscall1, full int serial in EAX, RET4. Accept native4 stack.
__attribute__((force_align_arg_pointer))
int NFS_THISCALL CarLoader::QueueRide(CarLoader* loader, frontend::RideInfo* ride) {
    RideQueueRequest request{ride};
    loader->CheckRideTexturePath(request);
    loader->AllocateRideQueueRecord(request);
    return loader->PublishRideQueueRecord(request);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0075c6c0, nfs::world::CarLoader::QueueRide);
NFS_DIAGNOSTIC_CODE(0x0075c6c0, nfs::world::CarLoader::QueueRide);
