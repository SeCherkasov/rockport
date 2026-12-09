#include "game/ai/navigation/traffic_observer_registry.h"

#include "core/hook.h"

namespace nfs::ai {
namespace {

unsigned VisitTrafficObservers(void* value) {
    const auto& observers = TrafficObservers();
    unsigned* const first = observers.data;
    unsigned* const last = first + static_cast<unsigned>(observers.count);
    // The stock visitor passes the length derived from these same bounds.
    return CodeAt<unsigned(void*, void*, int, void*)>(0x00432bf0u)(
        first, last, static_cast<int>(last - first), value);
}

}  // namespace
}  // namespace nfs::ai

NFS_BIND_CODE(0x00437d70, nfs::ai::VisitTrafficObservers);
NFS_DIAGNOSTIC_CODE(0x00437d70, nfs::ai::VisitTrafficObservers);
