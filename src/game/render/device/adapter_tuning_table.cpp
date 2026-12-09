#include "game/render/device/adapter_tuning_table.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include <cstddef>

namespace nfs::render {
namespace {

struct AdapterTuningRow {
    unsigned vendor;
    unsigned device;
    float value;
};
static_assert(sizeof(AdapterTuningRow) == 0x0c);
static_assert(offsetof(AdapterTuningRow, value) == 8);

constexpr AdapterTuningRow kAdapterTuningRows[] = {
    {0x000010deu, 0x00000091u, 4.0f},
    {0x000010deu, 0x00000045u, 4.0f},
    {0x000010deu, 0x00000040u, 4.0f},
    {0x000010deu, 0x00000041u, 4.0f},
    {0x000010deu, 0x00000211u, 4.0f},
    {0x000010deu, 0x00000212u, 4.0f},
    {0x000010deu, 0x00000215u, 4.0f},
    {0x000010deu, 0x000000f0u, 4.0f},
    {0x000010deu, 0x000000f0u, 4.0f},
    {0x000010deu, 0x000000f1u, 3.0f},
    {0x000010deu, 0x000000f1u, 3.0f},
    {0x000010deu, 0x000000f2u, 3.0f},
    {0x000010deu, 0x000000f2u, 3.0f},
    {0x000010deu, 0x000000f3u, 3.0f},
    {0x000010deu, 0x000000f3u, 3.0f},
    {0x000010deu, 0x00000342u, 3.0f},
    {0x000010deu, 0x00000341u, 3.0f},
    {0x000010deu, 0x00000333u, 3.0f},
    {0x000010deu, 0x00000338u, 3.0f},
    {0x000010deu, 0x00000331u, 3.0f},
    {0x000010deu, 0x00000330u, 3.0f},
    {0x000010deu, 0x00000312u, 3.0f},
    {0x000010deu, 0x00000311u, 3.0f},
    {0x000010deu, 0x00000323u, 2.0f},
    {0x000010deu, 0x00000322u, 2.0f},
    {0x000010deu, 0x00000321u, 2.0f},
    {0x000010deu, 0x00000320u, 2.0f},
    {0x000010deu, 0x00000332u, 3.0f},
    {0x000010deu, 0x00000282u, 3.0f},
    {0x000010deu, 0x00000280u, 3.0f},
    {0x000010deu, 0x00000302u, 3.0f},
    {0x000010deu, 0x00000309u, 3.0f},
    {0x000010deu, 0x00000301u, 3.0f},
    {0x000010deu, 0x00000308u, 3.0f},
    {0x000010deu, 0x0000018au, 2.0f},
    {0x000010deu, 0x00000180u, 2.0f},
    {0x000010deu, 0x00000181u, 2.0f},
    {0x000010deu, 0x00000182u, 2.0f},
    {0x000010deu, 0x00000281u, 3.0f},
    {0x000010deu, 0x00000289u, 2.0f},
    {0x000010deu, 0x00000288u, 2.0f},
    {0x000010deu, 0x00000286u, 2.0f},
    {0x000010deu, 0x000001f0u, 2.0f},
    {0x000010deu, 0x00000170u, 2.0f},
    {0x000010deu, 0x00000171u, 2.0f},
    {0x000010deu, 0x00000172u, 2.0f},
    {0x000010deu, 0x00000173u, 2.0f},
    {0x000010deu, 0x00000174u, 2.0f},
    {0x000010deu, 0x00000175u, 2.0f},
    {0x000010deu, 0x00000176u, 2.0f},
    {0x000010deu, 0x00000179u, 2.0f},
    {0x000010deu, 0x0000017au, 2.0f},
    {0x000010deu, 0x00000178u, 2.0f},
    {0x000010deu, 0x0000017bu, 2.0f},
    {0x000010deu, 0x00000253u, 2.0f},
    {0x000010deu, 0x00000251u, 2.0f},
    {0x000010deu, 0x00000250u, 2.0f},
    {0x000010deu, 0x0000025bu, 2.0f},
    {0x000010deu, 0x00000259u, 2.0f},
    {0x000010deu, 0x00000258u, 2.0f},
    {0x000010deu, 0x000002a0u, 1.0f},
    {0x000010deu, 0x00000151u, 1.0f},
    {0x000010deu, 0x000001a0u, 1.0f},
    {0x000010deu, 0x000001a0u, 1.0f},
    {0x000010deu, 0x00000201u, 1.0f},
    {0x000010deu, 0x00000202u, 1.0f},
    {0x000010deu, 0x00000203u, 1.0f},
    {0x000010deu, 0x00000113u, 1.0f},
    {0x000010deu, 0x00000200u, 1.0f},
    {0x000010deu, 0x00000112u, 1.0f},
    {0x000010deu, 0x00000112u, 1.0f},
    {0x000010deu, 0x00000112u, 1.0f},
    {0x000010deu, 0x00000152u, 1.0f},
    {0x000010deu, 0x00000153u, 1.0f},
    {0x000010deu, 0x00000111u, 1.0f},
    {0x000010deu, 0x00000111u, 1.0f},
    {0x000010deu, 0x00000110u, 1.0f},
    {0x000010deu, 0x00000150u, 1.0f},
    {0x000010deu, 0x00000150u, 1.0f},
    {0x000010deu, 0x00000150u, 1.0f},
    {0x000010deu, 0x00000101u, 1.0f},
    {0x000010deu, 0x00000102u, 1.0f},
    {0x000010deu, 0x00000103u, 1.0f},
    {0x000010deu, 0x00000100u, 1.0f},
    {0x00001002u, 0x00004e6au, 4.0f},
    {0x00001002u, 0x00004e4au, 4.0f},
    {0x00001002u, 0x00004e48u, 3.0f},
    {0x00001002u, 0x00004e68u, 3.0f},
    {0x00001002u, 0x00004e44u, 3.0f},
    {0x00001002u, 0x00004e64u, 3.0f},
    {0x00001002u, 0x00004e45u, 3.0f},
    {0x00001002u, 0x00004e65u, 3.0f},
    {0x00001002u, 0x00004172u, 3.0f},
    {0x00001002u, 0x00004152u, 3.0f},
    {0x00001002u, 0x00004150u, 3.0f},
    {0x00001002u, 0x00004170u, 3.0f},
    {0x00001002u, 0x00004152u, 3.0f},
    {0x00001002u, 0x00004151u, 3.0f},
    {0x00001002u, 0x00004172u, 2.0f},
    {0x00001002u, 0x00004e45u, 2.0f},
    {0x00001002u, 0x00004e65u, 2.0f},
    {0x00001002u, 0x00004164u, 2.0f},
    {0x00001002u, 0x00004144u, 2.0f},
    {0x00001002u, 0x00005960u, 2.0f},
    {0x00001002u, 0x00005940u, 2.0f},
    {0x00001002u, 0x00005961u, 2.0f},
    {0x00001002u, 0x00005941u, 2.0f},
    {0x00001002u, 0x00005834u, 0.0f},
    {0x00001002u, 0x00004966u, 2.0f},
    {0x00001002u, 0x0000496eu, 2.0f},
    {0x00001002u, 0x00004c66u, 2.0f},
    {0x00001002u, 0x00004c64u, 2.0f},
    {0x00001002u, 0x0000514cu, 2.0f},
    {0x00001002u, 0x0000514du, 2.0f},
    {0x00001002u, 0x0000514eu, 2.0f},
    {0x00001002u, 0x0000514fu, 2.0f},
    {0x00001002u, 0x00004242u, 2.0f},
    {0x00001002u, 0x00005157u, 1.0f},
    {0x00001002u, 0x00005157u, 1.0f},
    {0x00001002u, 0x00004c57u, 1.0f},
    {0x00001002u, 0x00004c58u, 1.0f},
    {0x00001002u, 0x00005144u, 1.0f},
    {0x00001002u, 0x00005145u, 1.0f},
    {0x00001002u, 0x00005146u, 1.0f},
    {0x00001002u, 0x00005147u, 1.0f},
    {0x00001039u, 0x00000315u, 1.0f},
    {0x00001039u, 0x00000000u, 1.0f},
    {0x00001039u, 0x00000000u, 1.0f},
    {0x00001039u, 0x00000000u, 1.0f},
    {0x00001039u, 0x00000000u, 1.0f},
    {0x0000102bu, 0x00000527u, 1.0f},
    {0x00003d3du, 0x00000000u, 1.0f},
    {0x00008086u, 0x00000000u, 0.0f},
    {0x00005333u, 0x00000000u, 0.0f},
    {0x00000000u, 0x00000000u, 0.0f},
};
static_assert(sizeof(kAdapterTuningRows) == 0x654);
static_assert(kAdapterTuningRows[134].vendor == 0u);

const AdapterTuningRow* FindAdapterTuning(unsigned vendor, unsigned device) {
    const auto* row = ::nfs::Opaque(kAdapterTuningRows);
    for (; row->vendor != 0u; ++row) {
        if (row->vendor == vendor && row->device == device) {
            return row;
        }
    }
    return nullptr;
}

}  // namespace

bool AdapterTuningTable::Contains(unsigned vendor, unsigned device) {
    return FindAdapterTuning(vendor, device) != nullptr;
}

float AdapterTuningTable::Lookup(unsigned vendor, unsigned device) {
    if (const auto* const row = FindAdapterTuning(vendor, device)) {
        return row->value;
    }
    return *reinterpret_cast<const float*>(NFS_AT(sharedUnitAndBaseInterface));
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006cb190, nfs::render::AdapterTuningTable::Lookup);
NFS_DIAGNOSTIC_CODE(0x006cb190, nfs::render::AdapterTuningTable::Lookup);
NFS_BIND_CODE(0x006cb1e0, nfs::render::AdapterTuningTable::Contains);
NFS_DIAGNOSTIC_CODE(0x006cb1e0, nfs::render::AdapterTuningTable::Contains);
