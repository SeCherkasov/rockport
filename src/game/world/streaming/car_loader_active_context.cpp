#include "game/world/original_data/objects.h"
#include "game/world/streaming/car_loader_active_context.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "game/file/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::world {
namespace {
static_assert(sizeof(std::uintptr_t) == sizeof(std::uint32_t));

volatile unsigned& ContextDepth() {
    return *reinterpret_cast<volatile unsigned*>(static_cast<int>(::nfs::world::kCarLoaderContextDepth.Address()));
}

volatile std::uint32_t& ActivePriorityWord() {
    return *reinterpret_cast<volatile std::uint32_t*>(NFS_AT_INT(defaultStreamingPriority));
}
}  // namespace

CarLoaderActiveContext* NFS_THISCALL CarLoaderActiveContext::Enter(
    CarLoaderActiveContext* frame, void* context) {
    // Native captures the original incoming word before touching the depth
    // or frame. Keep it independent of an aliased incoming stack cell.
    __asm__ __volatile__("" : "+r"(frame), "+r"(context) : : "memory");
    ContextDepth() = ContextDepth() + 1u;
    // The legacy ABI moves an opaque 32-bit argument; neither value is dereferenced.
    frame->previous = reinterpret_cast<void*>(static_cast<std::uintptr_t>(ActivePriorityWord()));
    ActivePriorityWord() = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(context));
    return frame;
}

void* NFS_THISCALL CarLoaderActiveContext::Leave(CarLoaderActiveContext* frame) {
    ContextDepth() = ContextDepth() - 1u;
    void* const previous = frame->previous;
    ActivePriorityWord() = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(previous));
    return previous;
}
}  // namespace nfs::world

NFS_BIND_CODE(0x0073aa60, nfs::world::CarLoaderActiveContext::Enter);
NFS_DIAGNOSTIC_CODE(0x0073aa60, nfs::world::CarLoaderActiveContext::Enter);
NFS_BIND_CODE(0x0073aa80, nfs::world::CarLoaderActiveContext::Leave);
NFS_DIAGNOSTIC_CODE(0x0073aa80, nfs::world::CarLoaderActiveContext::Leave);
