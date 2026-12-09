#include "game/ai/navigation/path_spot.h"
#include "game/world/roads/road_network_publication.h"
#include "game/ai/navigation/wroadsegment.h"
#include "game/world/roads/wroadnav.h"
#include "game/math/legacy/linepoint.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
namespace {

using Word = unsigned __attribute__((may_alias));

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// Original 0x00408BC0: ECX is the path record, not the navigator.
// Target and control triple are the two stack words; void, RET 8.
// Keep the original callback order and F32 mirror/measurement slots.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL path_spot::InitializeNavigator(const path_spot* self,
    world::WRoadNav* target, const float* extra) {
    const auto* const spot = self;
    const short index = spot->field_0;
    unsigned char* const record =
        static_cast<unsigned char*>(reinterpret_cast<void*>(::nfs::world::PublishedRoadNetwork().segments)) +
        22u * static_cast<unsigned>(static_cast<int>(index));

    float triple[3];
    WRoadSegment::ForwardDirection(
        reinterpret_cast<const WRoadSegment*>(record), triple);

    float amount = spot->field_8;
    if (spot->field_4 == 0) {
        amount = NFS_OBJ(sharedUnitAndBaseInterface, .unity) - amount;
        triple[0] = -triple[0];
        triple[1] = -triple[1];
        triple[2] = -triple[2];
    }

    world::WRoadNav::SetPathPolicy(target, 0);
    target->laneType = 3;
    target->navigationMode = 2;
    target->SeatOnLink(index, __builtin_bit_cast(unsigned, amount), extra, triple, 0);

    // 408c5c transports laneOffset as a raw word; 408c70 rounds the wide
    // Snap result to a binary32 slot before ChangeLanes reads that word.
    const unsigned lane = *reinterpret_cast<const volatile Word*>(&target->laneOffset);
    const volatile float measured = static_cast<float>(target->Snap(lane));
    const unsigned bits = *reinterpret_cast<const volatile Word*>(&measured);
    target->ChangeLanes(bits, 0);
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00408bc0, nfs::ai::path_spot::InitializeNavigator);
NFS_DIAGNOSTIC_CODE(0x00408bc0, nfs::ai::path_spot::InitializeNavigator);
