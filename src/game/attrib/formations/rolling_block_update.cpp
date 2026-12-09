#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/attrib/formations/rollingblockformation.h"

#include "core/hook.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
namespace {

using Measure = long double NFS_THISCALL (*)(void*);

Measure MeasurementSlot(void* object, unsigned offset) {
    Measure* table;
    __builtin_memcpy(&table, object, sizeof table);
    return table[offset / 4];
}

float Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}

}  // namespace

// Only the three point words and the row stride are needed by this operation.
// A row can overlap the formation's pointer cell, which is observed anew.
struct __attribute__((may_alias)) RollingBlockFormation::PointRow {
    volatile float sideways;
    volatile float flat;
    volatile float forward;
    unsigned char unk_0c[0x14];
};
static_assert(sizeof(RollingBlockFormation::PointRow) == 0x20);
static_assert(offsetof(RollingBlockFormation::PointRow, sideways) == 0);
static_assert(offsetof(RollingBlockFormation::PointRow, flat) == 4);
static_assert(offsetof(RollingBlockFormation::PointRow, forward) == 8);

struct RollingBlockFormation::ReachFrame {
    PointRow* first;
    long double reach;
};

RollingBlockFormation::ReachFrame RollingBlockFormation::MeasureReach(void* source) {
    volatile float measured = static_cast<float>(MeasurementSlot(source, 0x5c)(source));
    const long double scale = MeasurementSlot(this, 0x10)(this);
    const long double ratio = static_cast<long double>(measured) / scale;

    // 42F74E/751: both callbacks finish before these reads; capture the first
    // row before the blend value, so later overlapping stores cannot change it.
    PointRow* const first = points;
    const float blend = *static_cast<volatile float*>(&field_20);
    const long double part = static_cast<long double>(blend) *
        Constant(NFS_AT_INT(sharedFloat0p4));
    const long double reach = ratio * part +
        (static_cast<long double>(Constant(NFS_AT_INT(sharedUnitAndBaseInterface))) - part);
    return {first, reach};
}

void RollingBlockFormation::PublishOffsetPoint(unsigned index,
    unsigned factorAddress, long double reach, long double flat,
    long double forward) {
    const long double sideways = reach * Constant(factorAddress);
    PointRow* const row = points + index;
    row->sideways = static_cast<float>(sideways);
    row->flat = static_cast<float>(flat);
    row->forward = static_cast<float>(forward);
}

void RollingBlockFormation::PublishPoints(const ReachFrame& frame) {
    const long double flat = static_cast<long double>(
        Constant(NFS_AT_INT(sharedFloatZero))) * frame.reach;
    frame.first->sideways = static_cast<float>(flat);
    const long double forward = frame.reach * Constant(NFS_AT(sharedFloat14));
    frame.first->flat = static_cast<float>(flat);
    frame.first->forward = static_cast<float>(forward);

    // Keep the reach/flat/forward values wide across the F32 row stores.
    PublishOffsetPoint(1, NFS_AT(rdata_008918D4), frame.reach, flat, forward);
    PublishOffsetPoint(2, NFS_AT(earlySharedFloat2p5), frame.reach, flat, forward);
    PublishOffsetPoint(3, NFS_AT(earlySharedFloatNegativeFive), frame.reach, flat, forward);
    PublishOffsetPoint(4, NFS_AT(earlySharedFloatFive), frame.reach, flat, forward);
}

void RollingBlockFormation::Update(void* source) {
    const ReachFrame frame = MeasureReach(source);
    PublishPoints(frame);
}

void NFS_THISCALL RollingBlockFormation::UpdateNative(
    RollingBlockFormation* self, void*, void* source) {
    self->Update(source);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0042f730, nfs::attrib::RollingBlockFormation::UpdateNative);
NFS_DIAGNOSTIC_CODE(0x0042f730, nfs::attrib::RollingBlockFormation::UpdateNative);
