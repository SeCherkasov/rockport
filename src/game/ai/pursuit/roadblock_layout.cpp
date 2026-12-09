#if defined(__i386__)
#include "core/original_data/shared/early_shared_scalar_operands.h"
#endif
#include "game/ai/pursuit/roadblock_layout.h"

#include "core/original.h"
#if defined(__i386__)
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#endif
#include <bit>
#include <limits>
#include "game/math/precision_arithmetic.h"

namespace nfs::ai::cop {

namespace roadblock_layout_data {

// The two catalogs end in the zero-width record the native walk probes.
constinit RoadblockLayout standard[16] = {
    {8.0f, 2, {
        {1, -3.0f, 0.0f, 0.75f}, {1, 2.0f, -0.35f, 0.27f},
    }},
    {12.0f, 3, {
        {1, -5.2f, -2.0f, 0.875f}, {1, 0.0f, -2.0f, 0.12f},
        {1, 4.5f, -1.0f, 0.87f}, {2, -2.9f, 0.2f, 0.48f},
    }},
    {5.5f, 2, {
        {1, -2.0f, 0.0f, 0.26f}, {1, 2.0f, 5.0f, 0.48f},
        {2, 1.5f, 1.7f, 0.61f},
    }},
    {6.5f, 2, {
        {1, -2.0f, 0.0f, 0.75f}, {1, 3.0f, 4.0f, 0.25f},
        {2, 1.5f, 1.7f, 0.61f},
    }},
    {8.5f, 2, {
        {1, -0.9f, 0.0f, 0.72f}, {1, 4.0f, 0.0f, 0.32f},
        {2, -4.8f, -0.8f, 0.54f},
    }},
    {15.0f, 4, {
        {1, -5.0f, 0.0f, 0.71f}, {1, 1.0f, 0.0f, 0.29f},
        {1, 5.0f, 6.0f, 0.24f}, {1, 8.0f, 2.0f, 0.5f},
        {2, 4.1f, -1.4f, 0.57f}, {2, 6.1f, -1.4f, 0.43f},
    }},
    {13.0f, 3, {
        {1, -4.0f, 1.0f, 0.26f}, {1, -0.9f, -4.2f, 0.75f},
        {1, 5.0f, -4.0f, 0.26f}, {2, -3.3f, -2.2f, 0.4f},
        {2, -5.0f, -4.0f, 0.46f},
    }},
    {11.4f, 3, {
        {1, -4.4f, -1.2f, 0.65f}, {1, 0.0f, 2.4f, 0.24f},
        {1, 4.4f, -1.2f, 0.35f}, {2, 0.0f, -2.7f, 0.49f},
        {2, 2.1f, 0.0f, 0.35f}, {2, -2.1f, 0.0f, 0.65f},
    }},
    {12.1f, 3, {
        {1, -4.5f, 0.0f, 0.75f}, {1, 1.0f, 0.0f, 0.25f},
        {1, 4.0f, 4.5f, 0.72f}, {2, 4.3f, -1.2f, 0.48f},
        {2, 4.9f, 0.3f, 0.04f},
    }},
    {10.0f, 4, {
        {1, -4.5f, 0.0f, 0.27f}, {1, -0.3f, -4.0f, 0.75f},
        {1, 4.2f, -4.0f, 0.24f}, {1, 4.0f, 0.0f, 0.26f},
        {2, -4.9f, -5.0f, 0.51f}, {2, -4.2f, -3.3f, 0.53f},
    }},
    {14.0f, 4, {
        {1, -4.5f, 0.0f, 0.25f}, {1, 1.0f, 0.0f, 0.75f},
        {1, 0.0f, 5.4f, 0.25f}, {1, 5.3f, 5.4f, 0.22f},
        {2, -2.0f, 2.2f, 0.37f}, {2, 5.4f, -0.2f, 0.53f},
    }},
    {12.0f, 4, {
        {1, -4.3f, 0.0f, 0.74f}, {1, -5.0f, 4.0f, 0.75f},
        {1, 0.2f, 4.0f, 0.27f}, {1, 4.0f, 0.0f, 0.25f},
        {2, -0.7f, -1.0f, 0.355f}, {2, 0.7f, -1.0f, 0.635f},
    }},
    {22.0f, 4, {
        {1, -9.0f, 0.0f, 0.74f}, {1, -3.0f, 0.0f, 0.25f},
        {1, 3.0f, 0.0f, 0.75f}, {1, 9.0f, 0.0f, 0.25f},
        {2, 0.0f, -3.0f, 0.5f},
    }},
    {15.0f, 3, {
        {1, -5.9f, 0.0f, 0.74f}, {1, 0.0f, 0.0f, 0.25f},
        {1, 5.9f, 0.0f, 0.75f}, {2, 3.0f, -2.0f, 0.51f},
    }},
    {28.0f, 5, {
        {1, -12.0f, 0.0f, 0.74f}, {1, -6.0f, 0.0f, 0.25f},
        {1, 0.0f, 0.0f, 0.75f}, {1, 6.0f, 0.0f, 0.75f},
        {1, 12.0f, 0.0f, 0.25f}, {2, -3.0f, -3.4f, 0.5f},
    }},
    {},
};

constinit RoadblockLayout withSpikes[10] = {
    {8.0f, 1, {
        {1, -3.0f, 0.0f, 0.75f}, {3, 2.0f, -0.35f, 0.52f},
    }},
    {15.0f, 3, {
        {3, -5.0f, 0.0f, 0.51f}, {1, 1.0f, 0.0f, 0.29f},
        {1, 5.0f, 6.0f, 0.24f}, {1, 8.0f, 2.0f, 0.5f},
        {2, 4.1f, -1.4f, 0.57f}, {2, 6.1f, -1.4f, 0.43f},
    }},
    {15.0f, 2, {
        {1, -4.0f, 1.0f, 0.26f}, {1, -0.9f, -4.2f, 0.75f},
        {3, 5.0f, -4.0f, 0.52f}, {2, -3.3f, -2.2f, 0.4f},
        {2, -5.0f, -4.0f, 0.46f},
    }},
    {14.1f, 2, {
        {3, -4.8f, 0.0f, 0.5f}, {1, 1.0f, 0.0f, 0.25f},
        {1, 4.0f, 4.5f, 0.72f}, {2, 4.3f, -1.2f, 0.48f},
        {2, 4.9f, 0.3f, 0.04f},
    }},
    {12.0f, 3, {
        {1, -4.0f, 0.0f, 0.27f}, {3, -0.3f, -4.4f, 0.5f},
        {1, 4.8f, -4.0f, 0.24f}, {1, 4.0f, 0.0f, 0.26f},
        {2, -4.9f, -5.0f, 0.51f}, {2, -4.2f, -3.3f, 0.53f},
    }},
    {13.0f, 3, {
        {3, -4.0f, 0.0f, 0.51f}, {1, -5.0f, 4.0f, 0.75f},
        {1, 0.2f, 4.0f, 0.27f}, {1, 4.0f, 0.0f, 0.25f},
        {2, -0.7f, -1.0f, 0.355f}, {2, 0.7f, -1.0f, 0.635f},
    }},
    {21.0f, 2, {
        {3, -9.0f, 0.0f, 0.48f}, {1, -3.0f, 0.0f, 0.25f},
        {1, 3.0f, 0.0f, 0.75f}, {3, 9.0f, 0.0f, 0.52f},
        {2, 0.0f, -3.0f, 0.5f},
    }},
    {15.0f, 2, {
        {3, -5.2f, 0.0f, 0.51f}, {1, 0.0f, 0.0f, 0.25f},
        {1, 5.9f, 0.0f, 0.75f}, {2, 3.0f, -2.0f, 0.51f},
    }},
    {28.0f, 4, {
        {1, -12.0f, 0.0f, 0.74f}, {1, -6.0f, 0.0f, 0.25f},
        {3, -1.0f, 0.0f, 0.51f}, {1, 5.0f, 0.0f, 0.75f},
        {1, 11.0f, 0.0f, 0.25f},
    }},
    {},
};

}  // namespace roadblock_layout_data

namespace {
#if defined(__x86_64__)
bool HasWidth(const RoadblockLayout* record) {return record->width>0.1f;}
bool PositiveGap(const volatile float* distance,const RoadblockLayout* record,volatile unsigned* rounded) {
    return math::WithPrecision([&]<class Real>() {
        const auto gap=math::RoundCalculation<Real>(math::Calculation(*distance)-record->width);
        *rounded=std::bit_cast<unsigned>(math::StoreCalculation32(gap));return gap>0;
    });
}
bool Closer(volatile unsigned* rounded,const RoadblockComparison& best) {return std::bit_cast<float>(unsigned(*rounded))<best;}
#else
bool HasWidth(const RoadblockLayout* record) {
    unsigned short status;
    asm volatile("flds %[width]\n\t"
                 "fcomps " NFS_ASM_AT(earlySharedFloat0p1, +0x0, 0x00890cd4) "\n\tfnstsw %%ax"
                 : "=a"(status) : [width] "m"(record->width)
                 : "st", "memory");
    return (status & 0x4100u) == 0;
}

bool PositiveGap(const volatile float* distance, const RoadblockLayout* record,
                 volatile unsigned* rounded) {
    unsigned short status;
    // Publish FST32 to the original third argument without popping; the
    // positivity test still consumes the wide subtraction result.
    asm volatile("flds %[distance]\n\tfsubs %[width]\n\t"
                 "fsts %[rounded]\n\t"
                 "fcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\tfnstsw %%ax"
                 : "=a"(status), [rounded] "=m"(*rounded)
                 : [distance] "m"(*distance), [width] "m"(record->width)
                 : "st", "memory");
    return (status & 0x4100u) == 0;
}

bool Closer(volatile unsigned* rounded, const long double& best) {
    unsigned char below;
    // FCOMP, rather than FUCOM, retains the native unordered/exception mask.
    asm volatile("fldt %[best]\n\tflds %[rounded]\n\t"
                 "fcomp %%st(1)\n\tfnstsw %%ax\n\tfstp %%st(0)\n\t"
                 "testb $5,%%ah"
                 : "=@ccnp"(below)
                 : [best] "m"(best), [rounded] "m"(*rounded)
                 : "eax", "st", "st(1)", "cc", "memory");
    return below != 0;
}
#endif
}  // namespace

RoadblockLayout* RoadblockLayout::FindNearest(
        const RoadblockLayout* record, int capacity,
        const volatile float* distance, volatile unsigned* rounded, RoadblockComparison best) {
    const RoadblockLayout* found = nullptr;
    for (;;) {
        if (PositiveGap(distance, record, rounded) &&
            capacity >= static_cast<const volatile RoadblockLayout*>(record)->minimumCars &&
            Closer(rounded, best)) {
            found = record;
            // The winner keeps the rounded gap, not the wide difference.
#if defined(__x86_64__)
            best=std::bit_cast<float>(unsigned(*rounded));
#else
            asm volatile("flds %[rounded]\n\tfstpt %[best]"
                         : [best] "=m"(best) : [rounded] "m"(*rounded)
                         : "st", "memory");
#endif
        }
        ++record;
        if (!HasWidth(record)) break;
    }
    return const_cast<RoadblockLayout*>(found);
}

RoadblockLayout* RoadblockLayout::Select(float distance, int capacity, unsigned spikes) {
    const auto* const first = reinterpret_cast<const RoadblockLayout*>(
        (spikes & 0xffu) != 0 ? roadblock_layout_data::spikesAddress :
                               roadblock_layout_data::standardAddress);
#if defined(__x86_64__)
    if(!HasWidth(first))return nullptr;
    RoadblockComparison best=std::numeric_limits<float>::max();
#else
    long double best;
    unsigned short status;
    asm volatile("flds " NFS_ASM_AT(rdata_00890CD8, +0x0, 0x00890cd8) "\n\tflds %[width]\n\t"
                 "fcomps " NFS_ASM_AT(earlySharedFloat0p1, +0x0, 0x00890cd4) "\n\tfnstsw %%ax\n\t"
                 "fstpt %[best]"
                 : "=a"(status), [best] "=m"(best)
                 : [width] "m"(first->width) : "st", "st(1)", "memory");
    if ((status & 0x4100u) != 0) return nullptr;
#endif
    volatile unsigned rounded = spikes;
    return FindNearest(first, capacity, &distance, &rounded, best);
}

RoadblockLayout* RoadblockLayoutSelection::Walk(
        const RoadblockLayout* first, int capacity, const volatile float* distance,
        volatile unsigned* rounded, RoadblockComparison best) {
    return RoadblockLayout::FindNearest(first, capacity, distance, rounded, best);
}
}  // namespace nfs::ai::cop
