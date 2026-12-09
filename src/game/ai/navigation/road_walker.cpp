#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/world/roads/road_network.h"
#include "game/world/original_data/objects.h"
#include "game/world/roads/road_network_publication.h"
#include "game/world/roads/road_connections.h"
#include "game/ai/navigation/road_walker.h"
#include "game/ai/navigation/path_spot.h"
#include "game/world/roads/wroadnav.h"

#include "core/original.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
long double UMath_Normalize(float* vector);
}
namespace nfs::sweep13 {
void* NFS_THISCALL Constructor_77b9e0(void* self);
void NFS_THISCALL Destructor_76e220(void* self);
}

namespace nfs::ai {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// Mutable probe storage keeps the reference access used by EvaluateEnd;
// road-table reads below keep the value access used by Walk.
template <class T>
T& At(unsigned char* base, unsigned offset) {
    return *reinterpret_cast<T*>(base + offset);
}

template <class T>
T At(const unsigned char* base, unsigned offset) {
    return *reinterpret_cast<const T*>(base + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using ProbeOpenFn = void* NFS_THISCALL(void* probe);
using ProbeCloseFn = void NFS_THISCALL(void* probe);
using NormalizeFn = long double(float* vector);

const unsigned char* NodeAt(int number) {
    return reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().segments) + number * 22;
}

const unsigned char* WayAt(unsigned number) {
    return reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().nodes) + number * 32;
}

}  // namespace

// 0x00422d50. Straight connections keep walking in this frame; junctions
// recurse with the remaining budgets. The low mode byte alone is rewritten.
void RoadWalker::Walk(const Step* start, float reach, float span, unsigned mode) {
    walkCount = walkCount + 1;

    long double carried = start->along;
    int side = start->side;
    unsigned number = start->node;
    // The index into the node table is the signed word, not the zero-extended
    // one the number is otherwise carried as.
    const unsigned char* record = NodeAt(static_cast<short>(number));

    for (;;) {
        const unsigned flags = At<unsigned short>(record, 0x0a);
        if ((flags & 0x40u) != 0 && side == 0) {
            return;
        }

        // Never spilled: both divisions below go through the full width.
        const long double unit =
            static_cast<long double>(At<unsigned short>(record, 0x04)) *
            Global<const float>(NFS_AT(packedRoadSegmentLengthScale));

        // Only the low byte of the flag word is rewritten.
        const unsigned settled =
            ((mode & 0xffu) != 0 ||
             ((flags >> 1) & 1u) != ((flags >> 5) & 1u))
                ? 1u
                : 0u;
        mode = (mode & ~0xffu) | settled;

        if (reach > 0.0f) {
            const long double place =
                static_cast<long double>(reach) / unit + carried;
            if (place <= 1.0L) {
                reachStep.node =
                    static_cast<unsigned short>(number);
                reachStep.side = side;
                reachStep.along = static_cast<float>(place);
                reachStep.unk_0c = 0;
            }
        }

        const long double stretch = static_cast<long double>(span) / unit;
        const float spilled = static_cast<float>(stretch);
        if (stretch + carried <= 1.0L) {
            // The end of the budget. The mark takes the spilled stretch, not
            // the one the comparison just used.
            Step mark;
            mark.node = static_cast<unsigned short>(number);
            mark.side = side;
            mark.along =
                static_cast<float>(static_cast<long double>(spilled) + carried);
            mark.unk_0c = 0;
            EvaluateEnd(&mark, (mode & 0xffu) != 0);
            return;
        }

        const long double left = unit * (1.0L - carried);
        const unsigned char* const way =
            WayAt(At<unsigned short>(record, side * 2u));
        reach = static_cast<float>(static_cast<long double>(reach) - left);
        span = static_cast<float>(static_cast<long double>(span) - left);

        const unsigned char* const ahead =
            reinterpret_cast<const unsigned char*>(
                world::RoadNetwork::FindAttachedDirectionalSegment(
                    reinterpret_cast<const world::RoadJunction*>(way),
                    static_cast<unsigned short>(number)));
        if (ahead != nullptr) {
            side = WayAt(At<unsigned short>(ahead, 0x00)) == way ? 1 : 0;
            number = At<unsigned short>(ahead, 0x08);
            record = ahead;
            carried = 0.0L;
            continue;
        }

        // A fork. Every other node meeting at this way is walked in turn.
        if (endCount >= 10) {
            return;
        }
        int taken = 0;
        const unsigned char* cursor = way + 0x12;
        do {
            if (walkCount >= 0x20) {
                return;
            }
            if (taken >= At<unsigned char>(way, 0x10)) {
                return;
            }
            const unsigned short other = At<unsigned short>(cursor, 0);
            if (other != static_cast<unsigned short>(number)) {
                const unsigned char* const peer = NodeAt(other);
                const unsigned peer_flags = At<unsigned short>(peer, 0x0a);
                const bool barred =
                    (((peer_flags >> 13) | (peer_flags >> 12)) & 1u) != 0;
                const bool allowed =
                    requireNodeFlag15 == 0 ||
                    ((peer_flags >> 15) & 1u) != 0;
                if (!barred && allowed) {
                    Step mark;
                    mark.node = other;
                    mark.side =
                        WayAt(At<unsigned short>(peer, 0x00)) == way ? 1 : 0;
                    mark.along = 0.0f;
                    mark.unk_0c = 0;
                    Walk(&mark, reach, span, mode);
                }
            }
            ++taken;
            cursor += 2;
        } while (endCount < 10);
        return;
    }
}

// 0x00415f60. Compare the near and far probes with the current best end.
void RoadWalker::EvaluateEnd(const Step* end, unsigned char lifted) {
    endCount = endCount + 1;

    // The running score is kept at eighty bits, because every comparison below
    // looks at what is still on the register stack while the copy in memory is
    // the rounded one that the next sum reads back.
    long double running = candidateScore;
    float carried = static_cast<float>(running);
    if (lifted != 0) {
        running += Global<const float>(NFS_AT(earlySharedFloatFive));
        carried = static_cast<float>(running);
    }
    if (!(running < bestScore)) {
        return;
    }

    unsigned char near_probe[0x2e8];
    ::nfs::Named<ProbeOpenFn>(&::nfs::sweep13::Constructor_77b9e0)(near_probe);
    path_spot::InitializeNavigator(
        reinterpret_cast<const path_spot*>(end),
        reinterpret_cast<world::WRoadNav*>(near_probe), spanTarget);

    {
        // Flat: the middle component is dropped before the direction is taken.
        float heading[3];
        heading[0] = static_cast<float>(
            static_cast<long double>(At<float>(near_probe, 0x98)) -
            candidatePosition[0]);
        heading[2] = static_cast<float>(
            static_cast<long double>(At<float>(near_probe, 0xa0)) -
            candidatePosition[2]);
        heading[1] = 0.0f;
        ::nfs::Named<NormalizeFn>(&::nfs::math::UMath_Normalize)(heading);
        const long double turn =
            (static_cast<long double>(heading[2]) * this->heading[2] +
             static_cast<long double>(heading[1]) * this->heading[1]) +
            static_cast<long double>(heading[0]) * this->heading[0];
        running = (1.0L - turn) * Global<const float>(NFS_AT(sharedFloat16)) + carried;
        carried = static_cast<float>(running);
    }

    if (running < bestScore) {
        // Step twice toward the near hit: once from the owner's own place, and
        // once again from the place it is steering to. Only the first component
        // stays at eighty bits across both steps, because the other two are
        // written out and read back between them.
        const long double step = reachRatio;
        float target[3];
        {
            const long double first_across =
                (static_cast<long double>(At<float>(near_probe, 0x98)) -
                 candidatePosition[0]) *
                    step +
                candidatePosition[0];
            const float first_up = static_cast<float>(
                (static_cast<long double>(At<float>(near_probe, 0x9c)) -
                 candidatePosition[1]) *
                    step +
                candidatePosition[1]);
            const float first_along = static_cast<float>(
                (static_cast<long double>(At<float>(near_probe, 0xa0)) -
                 candidatePosition[2]) *
                    step +
                candidatePosition[2]);
            target[0] = static_cast<float>(
                (first_across - reachTarget[0]) * step +
                reachTarget[0]);
            target[1] = static_cast<float>(
                (static_cast<long double>(first_up) - reachTarget[1]) *
                    step +
                reachTarget[1]);
            target[2] = static_cast<float>(
                (static_cast<long double>(first_along) - reachTarget[2]) *
                    step +
                reachTarget[2]);
        }

        unsigned char far_probe[0x2e8];
        ::nfs::Named<ProbeOpenFn>(&::nfs::sweep13::Constructor_77b9e0)(far_probe);
        path_spot::InitializeNavigator(
            reinterpret_cast<const path_spot*>(&reachStep),
            reinterpret_cast<world::WRoadNav*>(far_probe), target);

        const float across = static_cast<float>(
            static_cast<long double>(At<float>(far_probe, 0x98)) -
            candidatePosition[0]);
        float heading[3];
        heading[0] = across;
        heading[2] = static_cast<float>(
            static_cast<long double>(At<float>(far_probe, 0xa0)) -
            candidatePosition[2]);
        heading[1] = 0.0f;
        ::nfs::Named<NormalizeFn>(&::nfs::math::UMath_Normalize)(heading);
        const long double far_turn =
            (static_cast<long double>(heading[2]) * this->heading[2] +
             static_cast<long double>(heading[1]) * this->heading[1]) +
            static_cast<long double>(heading[0]) * this->heading[0];
        const float far_cost = static_cast<float>(
            (1.0L - far_turn) * Global<const float>(NFS_AT(rdata_008910F4)));

        // The near probe's own facing, flattened the same way.
        float facing[3];
        facing[0] = At<float>(near_probe, 0xbc);
        facing[2] = At<float>(near_probe, 0xc4);
        facing[1] = 0.0f;
        ::nfs::Named<NormalizeFn>(&::nfs::math::UMath_Normalize)(facing);

        const unsigned short way = At<unsigned short>(far_probe, 0x8e);
        const long double facing_turn =
            (static_cast<long double>(facing[2]) * this->heading[2] +
             static_cast<long double>(facing[1]) * this->heading[1]) +
            static_cast<long double>(facing[0]) * this->heading[0];
        long double total = 1.0L - facing_turn;
        total = total + total;
        total = total + (static_cast<long double>(far_cost) + carried);
        if (way != knownNodes[0] &&
            way != knownNodes[1]) {
            total += Global<const float>(NFS_AT(earlySharedFloatTwo));
        }

        if (total < bestScore) {
            bestScore = static_cast<float>(total);
            // Copy the node and its scratch high half together, as the native MOV does.
            __builtin_memcpy(&unk_08, &candidateStep, sizeof unk_08);
            unk_0c = candidateStep.side;
            __builtin_memcpy(&unk_10, &candidateStep.along, sizeof unk_10);
            unk_14 = candidateStep.unk_0c;

            // The way is two bytes wide, but the original moves four: it fills
            // the low half of a scratch word and copies the whole of it. The
            // high half is whatever the slot held, and the slot last held the
            // bits of `across`. It is reproduced rather than left alone,
            // because the original does write those two bytes.
            unsigned scratch;
            __builtin_memcpy(&scratch, &across, sizeof scratch);

            scratch = (scratch & 0xffff0000u) | way;
            unk_18 = scratch;
            unk_1c = static_cast<signed char>(
                At<unsigned char>(far_probe, 0x8c));
            unk_20 = At<unsigned>(far_probe, 0x90);
            unk_24 = At<unsigned>(far_probe, 0x2c4);

            scratch = (scratch & 0xffff0000u) |
                      At<unsigned short>(near_probe, 0x8e);
            unk_28 = scratch;
            unk_2c = static_cast<signed char>(
                At<unsigned char>(near_probe, 0x8c));
            unk_30 = At<unsigned>(near_probe, 0x90);
            unk_34 = At<unsigned>(near_probe, 0x2c4);
        }

        ::nfs::Named<ProbeCloseFn>(&::nfs::sweep13::Destructor_76e220)(far_probe);
    }

    ::nfs::Named<ProbeCloseFn>(&::nfs::sweep13::Destructor_76e220)(near_probe);
}

}  // namespace nfs::ai
