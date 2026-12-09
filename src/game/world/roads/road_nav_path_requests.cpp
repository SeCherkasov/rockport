#include "game/world/roads/wroadnav.h"
#if defined(__x86_64__)
namespace nfs::world {
int WRoadNav::FindPathNow(WRoadNav* self, const void* target, const float* heading,
                         const unsigned char* allowed) {
    const auto* const point = static_cast<const float*>(target);
    const RoadSearchBindings& bindings = *self->searchBindings;
    RoadSearchRequest request{};
    request.sourceSegment = self->segmentIndex;
    request.sourceEnd = self->segmentEnd;
    request.mode = static_cast<unsigned>(self->field_7c);
    request.allowedShortcuts = allowed;
    __builtin_memcpy(request.target, point, sizeof(request.target));
    WRoadNav placement{};
    placement.movementBindings = self->movementBindings;
    placement.searchBindings = self->searchBindings;
    placement.navigationMode = 2;
    placement.field_7c = self->field_7c;
    placement.field_51 = self->field_51 != 0 && self->movementBindings->shortcutEnabled(
        self->movementBindings->sampling.road.records.context);
    placement.field_53 = self->field_53;
    placement.field_52 = self->field_52;
    placement.field_54 = self->field_54;
    bool placed = false;
    if (RoadSearchSourceAllowed(bindings.source, request)) {
        const float forward[3]{1.0f, 0.0f, 0.0f};
        InitializeAtPoint(&placement, point, heading != nullptr ? heading : forward, 0u, 0.0f);
        placed = placement.field_50 != 0;
    }
    request.targetSegment = placed ? placement.segmentIndex : -1;
    request.targetEnd = heading != nullptr && placed ? placement.segmentEnd : -1;
    request.shortcutContext = self;
    request.allowShortcut = bindings.allowShortcut;
    request.reverseContext = self;
    request.reverseSource = [](void* context) {
        auto* const navigator = static_cast<WRoadNav*>(context);
        navigator->Reverse();
        return navigator->segmentEnd;
    };
    request.publishRoute = [](void* context, int mode, int count, const unsigned short* path) {
        auto* const navigator = static_cast<WRoadNav*>(context);
        if (mode >= 0) navigator->navigationMode = mode;
        if (count >= 0) {
            navigator->field_2e0 = count;
            navigator->pathSegments = path;
        }
    };
    if (placed) {
        self->field_2da = static_cast<unsigned short>(placement.segmentIndex);
        self->unk_2d8 = 0;
        self->field_2dc = placement.segmentProgress;
        request.alreadyWalked = bindings.alreadyWalked(*self, placement.segmentIndex);
    }
    request.sourceSegment = self->segmentIndex;
    request.sourceEnd = self->segmentEnd;
    request.mode = static_cast<unsigned>(self->field_7c);
    __builtin_memcpy(request.position, self->position, sizeof(request.position));
    __builtin_memcpy(request.direction, self->segmentDirection, sizeof(request.direction));
    const bool answer = FindRoadPathNow(bindings.source, request, self->searchResult);
    self->field_2e0 = static_cast<int>(self->searchResult.path.size());
    self->pathSegments = self->searchResult.path.data();
    if (self->searchResult.navigationMode >= 0)
        self->navigationMode = self->searchResult.navigationMode;
    return answer ? 1 : 0;
}
}  // namespace nfs::world
#else
#include "game/world/roads/path_finder.h"
#include "game/world/roads/path_finder_publication.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"

namespace nfs::world {

void* WRoadNav::FindPathArguments(WRoadNav* self, PathFinder* queue,
                                const volatile unsigned* arguments) {
    if (self->pathSegments == nullptr) {
        self->pathSegments = static_cast<const unsigned short*>(
            memory::runtime::Allocate(0x3fcu));
    }
    void* found = queue->FindPending(self);
    if (found == nullptr) {
        // 788F67 reads the three caller cells only after Pending returns.
        const auto* const allowed =
            reinterpret_cast<const unsigned char*>(arguments[2]);
        const auto* const heading = reinterpret_cast<const float*>(arguments[1]);
        const auto* const target = reinterpret_cast<const void*>(arguments[0]);
        found = queue->Submit(self, target, heading, allowed);
    }
    return found;
}

bool WRoadNav::FindPath(const void* target, const float* heading,
                       const unsigned char* allowed) {
    auto* const queue = kPublishedPathFinder.VolatileRef();
    if (queue == nullptr) return false;
    const unsigned arguments[]{reinterpret_cast<unsigned>(target),
        reinterpret_cast<unsigned>(heading), reinterpret_cast<unsigned>(allowed)};
    return FindPathArguments(this, queue, arguments) != nullptr;
}

// 788F30: ECX=navigator, borrowed S4/S8/S12, RET12. The native AL
// publication retains upper EAX from the request pointer, or incoming EAX
// when there is no queue; successful queue lookup also publishes ECX=0/1.
bool NFS_THISCALL WRoadNav::FindPathEntry(
    WRoadNav*, const void*, const float*, const unsigned char*) {
    asm volatile(
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl %[queue],%%edi\n\tmovl %%ecx,%%esi\n\t"
        "testl %%edi,%%edi\n\tjz 1f\n\t"
        "leal 12(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tpushl %%edi\n\t"
        ".cfi_adjust_cfa_offset 4\n\tpushl %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "leal 12(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "xorl %%ecx,%%ecx\n\ttestl %%eax,%%eax\n\t"
        "setne %%cl\n\tmovb %%cl,%%al\n\tjmp 2f\n\t"
        "1: xorb %%al,%%al\n\t"
        "2: popl %%edi\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\tret $12"
        :: [queue] "m"(kPublishedPathFinder.Ref()),
           [body] "i"(&WRoadNav::FindPathArguments) : "memory");
}

// 788FA0 snapshots all three input words before FindPath, then reloads the
// global queue and drains its live ring. Full EAX=0/1, RET12.
int NFS_THISCALL WRoadNav::FindPathNow(WRoadNav* self, const void* target,
                                    const float* heading,
                                    const unsigned char* allowed) {
    if (!self->FindPath(target, heading, allowed)) return 0;
    auto* const queue = kPublishedPathFinder.VolatileRef();
    void* const sentinel = &queue->field_4c;
    while (queue->field_4c != sentinel) queue->Service(1000.0f);
    return self->field_2e0 > 0 ? 1 : 0;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00788f30, nfs::world::WRoadNav::FindPathEntry);
NFS_DIAGNOSTIC_CODE(0x00788f30, nfs::world::WRoadNav::FindPathEntry);
NFS_BIND_CODE(0x00788fa0, nfs::world::WRoadNav::FindPathNow);
NFS_DIAGNOSTIC_CODE(0x00788fa0, nfs::world::WRoadNav::FindPathNow);
#endif
