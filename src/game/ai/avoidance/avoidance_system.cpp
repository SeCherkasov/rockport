#include "game/ai/avoidance/avoidable.h"
#include "game/math/vectors/vector_constants.h"

#include "core/fill.h"
#include "core/original.h"
#include "game/memory/pools/fast_memory.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
namespace {

void RecordPair(void* first, void* second, void*) {
    AvoidanceSystem::RecordOverlap(static_cast<Avoidable*>(first),
                                   static_cast<Avoidable*>(second));
}

}  // namespace

void AvoidanceSystem::Update(void* context) {
    unsigned activeZ = 0;
    unsigned activeX = 0;
    auto* const sentinel = Registry().head;
    auto* node = static_cast<containers::RingLinks*>(sentinel->next);
    if (node != sentinel) {
        do {
            auto* const avoidable = reinterpret_cast<Avoidable*>(
                reinterpret_cast<containers::RingValueNode*>(node)->value);
            float position[3];
            CopyWords(position, ::nfs::math::vectorConstants.zeroVector, 3);
            float radius = 0.0f;
            if (avoidable->QueryBounds(position, &radius)) {
                SweepProxy* const proxy = avoidable->proxy;
                if (proxy == nullptr) {
                    auto* const block = static_cast<SweepProxy*>(
                        memory::FastMem::Global().Allocate(sizeof(SweepProxy), nullptr));
                    if (block != nullptr) {
                        block->Initialize(physics::SweepSpace::Avoidance(),
                                          avoidable, position, radius);
                        avoidable->proxy = block;
                    } else {
                        avoidable->proxy = nullptr;
                    }
                } else {
                    proxy->x.minimum.pendingKey = position[0] - radius;
                    proxy->x.maximum.pendingKey = position[0] + radius;
                    proxy->z.minimum.pendingKey = position[2] - radius;
                    proxy->z.maximum.pendingKey = position[2] + radius;
                    SweepProxy* const updated = avoidable->proxy;
                    if (updated->x.minimum.next != &updated->x.maximum) ++activeX;
                    if (updated->z.minimum.next != &updated->z.maximum) ++activeZ;
                }
            } else if (avoidable->proxy != nullptr) {
                SweepProxy* const proxy = avoidable->proxy;
                proxy->Detach();
                memory::FastMem::Global().Free(proxy, sizeof(SweepProxy), nullptr);
                avoidable->proxy = nullptr;
            }
            avoidable->ClearOverlaps();
            node = static_cast<containers::RingLinks*>(node->next);
        } while (node != Registry().head);
    }
    const physics::SweepSpace space = physics::SweepSpace::Avoidance();
    space.Sort();
    space.ForEachOverlap(activeX < activeZ ? 1 : 0, RecordPair, context);
}

}  // namespace nfs::ai
