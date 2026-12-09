#include "game/sim/service_slot.h"
#include "game/sim/service_factory_registry.h"

namespace nfs::sim {
namespace {
typedef unsigned ArgumentWord __attribute__((may_alias));
}

void* SimObject::PostService(unsigned hash, const void* description) {
    volatile unsigned arguments[]{hash, reinterpret_cast<unsigned>(description)};
    return PostServiceArguments(arguments);
}

void* SimObject::PostServiceArguments(volatile unsigned* arguments) {
    auto* const cells = reinterpret_cast<volatile ArgumentWord*>(arguments);
    const void* const description = reinterpret_cast<const void*>(cells[1]);
    const unsigned hash = cells[0];
    void* const posted = ServiceFactoryRegistry::Post(hash, this, description);
    if (posted != nullptr) {
        const unsigned count = serviceCount;
        serviceCount = count + 1u;
    }
    return posted;
}

void SingleServiceSlot::PostOnce(unsigned hash, const void* description) {
    volatile unsigned arguments[]{hash, reinterpret_cast<unsigned>(description)};
    PostOnceArguments(arguments);
}

void SingleServiceSlot::PostOnceArguments(volatile unsigned* arguments) {
    if (pending != nullptr) return;
    void* const posted = object.PostServiceArguments(arguments);
    auto* const capturedTable = reinterpret_cast<ServiceSlotTable*>(object.table);
    pending = posted;
    capturedTable->changed(this);
}

}  // namespace nfs::sim
