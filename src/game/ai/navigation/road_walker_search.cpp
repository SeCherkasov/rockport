#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/array/road_array_tables.h"
#include "game/memory/pools/fast_memory.h"
#include "game/stl/original_data/low_rdata.h"
#include "game/time/clock.h"
#include "game/world/roads/road_network_publication.h"
#include "game/world/spatial/wgrid_publication.h"
#include "game/world/roads/road_network_header_state.h"
#include "platform/runtime_cleanup.h"
#include <algorithm>
#include <cstring>
#include "game/memory/legacy/memory.h"
#include "game/world/spatial/wgrid.h"
#include "game/containers/record_range32.h"
#include "game/world/roads/road_network.h"
#include "game/world/roads/wroadnav.h"
#include "game/world/roads/road_connections.h"
#include "game/ai/navigation/road_walker.h"
#include "game/world/roads/road_nav_placement.h"

#include "core/field.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/stl/algorithms/fillrecords.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
long double SecondsSinceReading(unsigned reading);
}  // namespace nfs::frontend
namespace nfs::math {
long double UMath_Normalize(float* vector);
}  // namespace nfs::math


namespace nfs::ai {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// Foreign navigation and scratch-container providers stay at their proven
// physical interfaces; they do not form part of RoadWalker storage.
using NormalizeFn = long double(float* vector);
using ReserveFn = void NFS_THISCALL(void* self, int count);
using PlainFn = void NFS_THISCALL(void* self);
using FillFn = void*(void* where, unsigned count,
                               const void* value);
using InsertNFn = void NFS_THISCALL(void* vector, void* where,
                                              unsigned count,
                                              const void* value);
using ElapsedFn = long double(unsigned since);

using RawWord = unsigned __attribute__((may_alias));

// Query-private integer preparation; no pointer escapes into navigation.
struct RoadKeys {
    unsigned char* volatile seen = nullptr;
    short* volatile keys = nullptr;
    short* volatile pending = nullptr;
    unsigned volatile pendingCapacity = 0;
    unsigned size = 0;
    unsigned capacity = 0;
    unsigned cells[4] = {};

    bool Add(unsigned key) {
        const unsigned bits = static_cast<unsigned short>(key);
        const unsigned mask = 1u << (bits & 7u);
        if ((seen[bits >> 3] & mask) != 0) return true;
        if (size == capacity) {
            const unsigned grown = capacity == 0 ? 64u : capacity * 2u;
            auto* const buffer = static_cast<short*>(
                memory::FastMem::Global().Allocate(grown * sizeof(short), nullptr));
            if (buffer == nullptr) return false;
            pendingCapacity = grown;
            pending = buffer;
            if (size != 0) std::memcpy(buffer, keys, size * sizeof(short));
            // Keep the replacement registered through copying and old release.
            ReleaseActiveKeys();
            keys = pending;
            capacity = pendingCapacity;
            pending = nullptr;
            pendingCapacity = 0;
        }
        keys[size++] = static_cast<short>(bits);
        seen[bits >> 3] |= mask;
        return true;
    }
    void Order() {
        if (size < 4096) {
            if (size > 1) std::sort(keys, keys + size);
            return;
        }
        // Add establishes one set bit per stored key and sufficient capacity.
        // Enumerate negative signed keys first, preserving ascending score ties.
        unsigned output = 0;
        for (unsigned span = 0; span < 8; ++span) {
            const unsigned firstByte = ((span + 4u) & 7u) * 1024u;
            for (unsigned byte = firstByte; byte < firstByte + 1024u; ++byte) {
                unsigned bits = seen[byte];
                while (bits) {
                    const unsigned bit = static_cast<unsigned>(__builtin_ctz(bits));
                    keys[output++] = static_cast<short>(byte * 8u + bit);
                    bits &= bits - 1u;
                }
            }
        }
    }
    void ReleaseActiveKeys() {
        short* const heldKeys = keys;
        const unsigned heldCapacity = capacity;
        keys = nullptr;
        capacity = 0;
        if (heldKeys != nullptr)
            memory::FastMemFree(memory::kFastMem, heldKeys, heldCapacity * sizeof(short), nullptr);
    }
    void ReleaseKeys() {
        short* const heldPending = pending;
        const unsigned heldCapacity = pendingCapacity;
        pending = nullptr;
        pendingCapacity = 0;
        // Do not release a promoted pending owner twice.
        if (heldPending != nullptr) {
            if (heldPending == keys) { keys = nullptr; capacity = 0; }
            memory::FastMemFree(memory::kFastMem, heldPending, heldCapacity * sizeof(short), nullptr);
        }
        ReleaseActiveKeys();
        unsigned char* const heldSeen = seen;
        seen = nullptr;
        if (heldSeen != nullptr)
            memory::FastMemFree(memory::kFastMem, heldSeen, 8192u, nullptr);
    }
    void Cleanup() { ReleaseKeys(); }
};

}  // namespace

// 0x00441c80. Gather and score nearby road positions before walking them.

bool RoadWalker::Find(const float* position, const float* direction, float reach,
                      float span, unsigned node, int side) {
    RoadKeys scratch;
    auto operation = [&]() -> bool {
    const unsigned ticker = ::nfs::time::ReadTicker();
    void* const grid = ::nfs::world::PublishedWGrid().activeGrid;

    // 0x00441CA6..0x00441D30: heading, ratio, node, node straight ahead.
    float* const searchHeading = heading;
    const long double ratio =
        static_cast<long double>(reach) / static_cast<long double>(span);
    const RawWord* const words = reinterpret_cast<const RawWord*>(direction);
    ::nfs::StoreWord<unsigned>(heading, 0, words[0]);
    ::nfs::StoreWord<unsigned>(heading, 4, words[1]);
    ::nfs::StoreWord<unsigned>(heading, 8, words[2]);
    knownNodes[0] = static_cast<unsigned short>(node);
    knownNodes[1] = 0xffff;
    reachRatio = static_cast<float>(ratio);
    if (static_cast<short>(node) >= 0) {
        const unsigned short way = At<unsigned short>(
            reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().segments),
            (static_cast<short>(node) * 11 + side) * 2);
        const unsigned char* const ahead =
            reinterpret_cast<const unsigned char*>(
                world::RoadNetwork::FindAttachedDirectionalSegment(
                    reinterpret_cast<const world::RoadJunction*>(
                        reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().nodes) + way * 32u),
                    static_cast<unsigned short>(node)));
        if (ahead != nullptr) {
            knownNodes[1] =
                *reinterpret_cast<const unsigned short*>(ahead + 0x8);
        }
    }
    ::nfs::Named<NormalizeFn>(&::nfs::math::UMath_Normalize)(searchHeading);
    for (unsigned i = 0; i < 3; ++i) {
        reachTarget[i] = static_cast<float>(
            static_cast<long double>(reach) * searchHeading[i] + position[i]);
    }
    for (unsigned i = 0; i < 3; ++i) {
        spanTarget[i] = static_cast<float>(
            static_cast<long double>(span) * searchHeading[i] + position[i]);
    }

    // 0x00441DA6..0x00441DDE: the set and the cell list.
    scratch.seen = static_cast<unsigned char*>(
        memory::FastMem::Global().Allocate(8192u, nullptr));
    if (scratch.seen == nullptr) return false;
    std::memset(scratch.seen, 0, 8192u);
    auto& cells = scratch.cells;
    cells[1] = 0;
    cells[2] = 0;
    cells[3] = 0;
    cells[0] = NFS_AT(roadCellArrayTable);
    CodeAt<ReserveFn>(0x0041b250u)(cells, 0x40);
    world::WGrid::CollectCellsAroundPoint(
        ::nfs::world::PublishedWGrid().activeGrid, position, 25.0f, cells);

    // 0x00441E0F..0x00441EB7: every node key of every cell.
    for (unsigned* cell = reinterpret_cast<unsigned*>(cells[1]);
         cell != reinterpret_cast<unsigned*>(cells[1]) + cells[3]; ++cell) {
        unsigned char* const bucket = At<unsigned char**>(grid, 0x20)[*cell];
        if (bucket == nullptr) {
            continue;
        }
        const int keys = At<unsigned char>(bucket, 0xb);
        for (int k = 0; k < keys; ++k) {
            unsigned key = At<unsigned>(
                bucket + At<unsigned short>(bucket, 0x12) + 0x14, k * 4u);
            if (requireNodeFlag15 != 0) {
                const unsigned flags = At<unsigned short>(
                    reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().segments) +
                        static_cast<short>(key) * 0x16,
                    0xa);
                if (((flags >> 15) & 1u) == 0) {
                    continue;
                }
            }
            if (!scratch.Add(key)) {
                CodeAt<PlainFn>(0x0042cbf0u)(cells);
                return false;
            }
        }
    }

    // 0x00441EBF..0x00441F1A: the nav and the record vector.
    alignas(8) unsigned char nav[0x2e8];
    auto* const navigator = reinterpret_cast<world::WRoadNav*>(nav);
    navigator->Initialize();
    world::WRoadNav::SetPathPolicy(navigator, 0);
    At<int>(nav, 0x80) = 3;
    At<int>(nav, 0x78) = 2;
    unsigned vector[4];  // [0] is the allocator, never written
    vector[1] = 0;
    vector[2] = 0;
    vector[3] = 0;
    scratch.Order();
    int wanted = static_cast<int>(scratch.size);
    if (wanted <= 0x21) {
        wanted = 0x21;
    }
    ::nfs::CodeAt<ReserveFn>(0x00438810u)(vector, wanted);

    // 0x00441F30..0x004421F7: one record per key, in tree order.
    for (unsigned item = 0; item < scratch.size; ++item) {
        const unsigned short key = static_cast<unsigned short>(scratch.keys[item]);
        if (static_cast<short>(key) < static_cast<int>(::nfs::world::PublishedRoadNetworkCounts().segments)) {
            ::nfs::world::RoadNavPlacement::Place(
                reinterpret_cast<::nfs::world::WRoadNav*>(nav), key, position,
                searchHeading, 0);
            const unsigned char mark = At<unsigned char>(
                reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().segments) +
                    At<short>(nav, 0x8e) * 0x16,
                0xa);
            if (((mark >> 6) & 1u) != 0 && At<unsigned char>(nav, 0x8c) == 0) {
                navigator->Reverse();
            }
            volatile float lane = static_cast<float>(
                navigator->Snap(At<unsigned>(nav, 0x2c4)));
            if (lane != At<float>(nav, 0x2c4)) {
                navigator->ChangeLanes(
                    *reinterpret_cast<const volatile RawWord*>(&lane), 0);
            }

            // 0x00441FC8..0x00442041: the two clamped distances.
            const long double c0 = Global<const float>(NFS_AT(sharedFloatZero));
            const long double deep =
                static_cast<long double>(position[2]) - At<float>(nav, 0xa0);
            const long double wide =
                static_cast<long double>(position[0]) - At<float>(nav, 0x98);
            volatile float flat = wide * wide + deep * deep;
            long double across = ::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(flat) -
                                 Global<const float>(NFS_AT(earlySharedFloatTwo));
            if (c0 > across) {
                across = c0;
            }
            long double high =
                __builtin_fabsl(static_cast<long double>(position[1]) -
                                At<float>(nav, 0x9c)) -
                Global<const float>(NFS_AT(earlySharedFloatTwo));
            if (c0 > high) {
                high = c0;
            }
            volatile float score = static_cast<float>(
                high * Global<const float>(NFS_AT(rdata_00890604)) + across);

            // 0x00442047..0x004420D2: the nav's flat heading, normalised.
            volatile float hx = At<float>(nav, 0xbc);
            volatile float hy = 0.0f;
            const float hz = At<float>(nav, 0xc4);
            volatile float length2 = static_cast<long double>(hx) * hx +
                                     static_cast<long double>(hz) * hz;
            const long double length =
                ::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(length2);
            long double depth;
            if (length == c0) {
                depth = hz;
            } else {
                const long double inverse =
                    Global<const float>(NFS_AT(sharedUnitAndBaseInterface)) / length;
                hx = static_cast<float>(hx * inverse);
                hy = static_cast<float>(c0 * inverse);
                depth = inverse * hz;
            }

            // 0x004420D4..0x0044214C: the record.
            const long double dot =
                (static_cast<long double>(hy) * searchHeading[1] +
                 depth * searchHeading[2]) +
                static_cast<long double>(hx) * searchHeading[0];
            const long double turn = Global<const float>(NFS_AT(sharedUnitAndBaseInterface)) - dot;
            alignas(4) unsigned char record[0x20];
            At<int>(record, 0x8) = static_cast<signed char>(
                At<unsigned char>(nav, 0x8c));
            At<unsigned short>(record, 0x4) = At<unsigned short>(nav, 0x8e);
            At<unsigned>(record, 0xc) = At<unsigned>(nav, 0x90);
            At<unsigned>(record, 0x10) = At<unsigned>(nav, 0x2c4);
            At<unsigned>(record, 0x14) = At<unsigned>(nav, 0x98);
            At<unsigned>(record, 0x18) = At<unsigned>(nav, 0x9c);
            At<unsigned>(record, 0x1c) = At<unsigned>(nav, 0xa0);
            At<float>(record, 0x0) =
                static_cast<float>(turn + turn + score);

            // 0x00442150..0x004421A3: appended.
            const unsigned begin = vector[1];
            if (begin != 0 &&
                static_cast<unsigned>(static_cast<int>(vector[2] - begin) >>
                                      5) <
                    static_cast<unsigned>(static_cast<int>(vector[3] - begin) >>
                                          5)) {
                ::nfs::Named<FillFn>(
                    &::nfs::stl::FillRecords_425a80)(
                    reinterpret_cast<void*>(vector[2]), 1, record);
                vector[2] += 0x20;
            } else {
                ::nfs::CodeAt<InsertNFn>(0x00436210u)(
                    vector, reinterpret_cast<void*>(vector[2]), 1, record);
            }
        }

    }

    void* const pool = reinterpret_cast<void*>(NFS_AT(fastMemoryPool));
    const char* const tag = reinterpret_cast<const char*>(NFS_AT(stlPoolTag));
    unsigned char* const first = reinterpret_cast<unsigned char*>(vector[1]);
    unsigned char* const last = reinterpret_cast<unsigned char*>(vector[2]);
    const int count = static_cast<int>(last - first) >> 5;

    // 0x004421FD..0x0044229E: nothing to walk from.
    if (first == nullptr || count == 0) {
        if (first != nullptr) {
            ::nfs::memory::FastMemFree(
                static_cast<::nfs::memory::FastMem*>(pool), first,
                static_cast<unsigned>(
                    (static_cast<int>(vector[3] - vector[1]) >> 5) << 5),
                tag);
        }
        navigator->Destroy();
        CodeAt<PlainFn>(0x0042cbf0u)(cells);
        scratch.ReleaseKeys();
        return false;
    }

    // 0x004422A3..0x0044234A: the walk from the best records.
    ::nfs::containers::RecordRange32::Sort(
        reinterpret_cast<::nfs::containers::RawRecord32*>(first),
        reinterpret_cast<::nfs::containers::RawRecord32*>(last), count);
    walkCount = 0;
    endCount = 0;
    bestScore = __FLT_MAX__;
    for (unsigned char* entry = first;
         walkCount < 0x20 &&
         entry != reinterpret_cast<unsigned char*>(vector[2]);
         entry += 0x20) {
        const float value = At<float>(entry, 0x0);
        candidateScore = value;
        if (value >= bestScore) {
            break;
        }
        ::nfs::StoreWord<unsigned>(&candidateStep, 0, At<unsigned>(entry, 0x4));
        ::nfs::StoreWord<unsigned>(&candidateStep.side, 0, At<unsigned>(entry, 0x8));
        ::nfs::StoreWord<unsigned>(&candidateStep.along, 0, At<unsigned>(entry, 0xc));
        ::nfs::StoreWord<unsigned>(&candidateStep.unk_0c, 0, At<unsigned>(entry, 0x10));
        ::nfs::StoreWord<unsigned>(candidatePosition, 0, At<unsigned>(entry, 0x14));
        ::nfs::StoreWord<unsigned>(candidatePosition, 4, At<unsigned>(entry, 0x18));
        ::nfs::StoreWord<unsigned>(candidatePosition, 8, At<unsigned>(entry, 0x1c));
        Walk(&candidateStep, reach, span, 0);
        if (endCount >= 10) {
            break;
        }
    }

    // 0x00442350..0x004423FE: the clock, the answer, the cleanup.
    const long double spent =
        ::nfs::Named<ElapsedFn>(&::nfs::frontend::SecondsSinceReading)(ticker);
    NFS_OBJ(data_0090D5FC) =
        static_cast<float>(spent + NFS_OBJ(data_0090D5FC));
    const bool found =
        bestScore < Global<const float>(NFS_AT(rdata_00890CD8));
    ::nfs::memory::FastMemFree(
        static_cast<::nfs::memory::FastMem*>(pool), first,
        static_cast<unsigned>((static_cast<int>(vector[3] - vector[1]) >> 5)
                              << 5),
        tag);
    navigator->Destroy();
    CodeAt<PlainFn>(0x0042cbf0u)(cells);
    // Match the old temporary-tree cleanup position after elapsed accounting.
    scratch.ReleaseKeys();
    return found;
    };
    struct Invocation { decltype(operation)* body; RoadKeys* scratch; bool result; };
    Invocation invocation{&operation, &scratch, false};
    platform::RunWithRuntimeCleanup(
        [](void* payload) {
            auto& call = *static_cast<Invocation*>(payload);
            call.result = (*call.body)();
        },
        [](void* payload) { static_cast<Invocation*>(payload)->scratch->Cleanup(); },
        &invocation);
    return invocation.result;
}

}  // namespace nfs::ai

