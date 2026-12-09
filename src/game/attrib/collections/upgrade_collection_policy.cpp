// Upgrade collection policy: interpolate endpoints or apply a factor table.
// 0x00677CE0 and 0x00677B20 are native thiscall3, full-self replies, RET12.
// The accepted bodies already omit native unwind; explicit normal cleanup stays.
#include <bit>

#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/instances/attrib.h"
#include "platform/debug_break.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
namespace {
// Preserve the existing endpoint loads at 0x00677D18 and 0x00677D58.
float Constant(unsigned address) {
    return *::nfs::OpaqueAt<const float>(address);
}

constexpr auto kOne = NFS_DATA_LOCATION(sharedUnitAndBaseInterface);  // 1.0f
constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);  // 0.0f

// 'part_upgrade', 0x008A9A64. The name the mixed collection is given.
const char* const kBlendName = reinterpret_cast<const char*>(NFS_AT(rdata_008A9A64));

// The value types the mixer knows, from data/hash_names.txt. Anything else
// is a debug break at 0x0045CD20.
constexpr unsigned kTypeFloat = 0x3c16ec5eu;  // EA::Reflection::Float
constexpr unsigned kTypePair  = 0x4cb36381u;  // AxlePair
constexpr unsigned kTypeInt   = 0x5763da41u;  // EA::Reflection::Int32

using HandleIterFn    = CollectionIter* NFS_THISCALL(CollectionHandle*,
                                                     CollectionIter*);
using IterNextFn      = bool NFS_THISCALL(CollectionIter*);
using FindCursorFn    = EntryCursor* NFS_THISCALL(CollectionHandle*,
                                                  EntryCursor*, unsigned);
using CursorCountFn   = unsigned NFS_THISCALL(EntryCursor*);
using CursorTypeFn    = unsigned NFS_THISCALL(const EntryCursor*);
using CursorReleaseFn = void NFS_THISCALL(EntryCursor*);
using AddAttributeFn  = bool NFS_THISCALL(CollectionHandle*, unsigned, unsigned);
using ReleaseHandleFn = void NFS_THISCALL(CollectionHandle*);

const char* const kScaleName = reinterpret_cast<const char*>(NFS_AT(rdata_008A9A54));

// Scalar cursors answer only index zero; array cursors resolve each slot.
void* CursorSlot(EntryCursor* cursor, int index) {
    void* const value = cursor->value;
    if (value == nullptr) {
        return CursorGetValuePtr(cursor, index);
    }
    return (index != 0) ? nullptr : value;
}

}  // namespace

void CollectionHandle::NameUpgradeCollection(
    CollectionHandle* self, const char* label) {
    const unsigned name = MakeUpgradeKey(self, label, 0);
    BindUpgradeKey(self, name, 0);
}

CollectionHandle* NFS_THISCALL CollectionHandle::BlendUpgradeAttributes(
    CollectionHandle* self, CollectionRef* low, CollectionRef* high,
    float amount) {
    // 0x00677D0C.
    self->InitializeFromRef(low, 0, nullptr);

    // 0x00677D18. At or past the top the answer is the upper collection and
    // nothing is mixed.
    if (amount >= Constant(NFS_LOCATION_ADDRESS(kOne))) {
        ResolveReference(self, high);  // 0x00677D37
        return self;
    }

    // 0x00677D58. At or below the bottom the handle already holds the lower
    // collection, so there is nothing left to do -- and the jump at
    // 0x00677D63 goes straight to the epilogue, past the releases, because
    // neither handle below has been built yet.
    if (!(amount > Constant(NFS_LOCATION_ADDRESS(kZero)))) {
        return self;
    }

    ResolveReference(self, low);  // 0x00677D6C

    NameUpgradeCollection(self, kBlendName);

    // 0x00677D99 and 0x00677DAF. Two handles of their own, one per end.
    CollectionHandle upper;
    upper.InitializeFromRef(high, 0, nullptr);
    CollectionHandle lower;
    lower.InitializeFromRef(low, 0, nullptr);

    // 0x00677DC2. The walk is over the upper collection's keys.
    CollectionIter iter;
    ::nfs::Named<HandleIterFn>(&::nfs::attrib::HandleIter)(&upper, &iter);

    unsigned key = iter.key;
    if (key != 0) {  // 0x00677DCB
        for (;;) {
            EntryCursor from_upper;
            ::nfs::Named<FindCursorFn>(&::nfs::attrib::HandleFindCursor)(&upper, &from_upper, key);
            EntryCursor from_lower;
            ::nfs::Named<FindCursorFn>(&::nfs::attrib::HandleFindCursor)(&lower, &from_lower, key);

            // 0x00677E22. The longer of the two, not the shorter: the lerp
            // helpers answer zero for a slot the shorter array does not
            // have, so the mix is defined past its end.
            unsigned count =
                ::nfs::Named<CursorCountFn>(&::nfs::attrib::CursorGetCount)(&from_lower);
            const unsigned upper_count =
                ::nfs::Named<CursorCountFn>(&::nfs::attrib::CursorGetCount)(&from_upper);
            if (upper_count > count) {
                count = upper_count;
            }

            // 0x00677E3C. Two ends of different types are not mixed at all.
            const unsigned lower_type =
                ::nfs::Named<CursorTypeFn>(&::nfs::attrib::CursorGetTypeKey)(&from_lower);
            const unsigned upper_type =
                ::nfs::Named<CursorTypeFn>(&::nfs::attrib::CursorGetTypeKey)(&from_upper);
            if (upper_type == lower_type && count != 0) {
                // 0x00677E50.
                ::nfs::Named<AddAttributeFn>(&::nfs::attrib::HandleAddAttribute)(self, key, count);

                EntryCursor into;
                ::nfs::Named<FindCursorFn>(&::nfs::attrib::HandleFindCursor)(self, &into, key);

                // 0x00677E6E. Asked again off the lower cursor, as the
                // original asks it.
                const unsigned type =
                    ::nfs::Named<CursorTypeFn>(&::nfs::attrib::CursorGetTypeKey)(&from_lower);

                for (unsigned index = 0; index < count; ++index) {
                    switch (type) {  // 0x00677E80
                    case kTypeFloat:
                        EntryCursor::InterpolateFloat(
                            &from_lower, &from_upper, std::bit_cast<int>(index),
                            amount, &into);
                        break;
                    case kTypePair:
                        EntryCursor::InterpolatePair(
                            &from_lower, &from_upper, std::bit_cast<int>(index),
                            amount, &into);
                        break;
                    case kTypeInt:
                        EntryCursor::InterpolateInteger(
                            &from_lower, &from_upper, std::bit_cast<int>(index),
                            amount, &into);
                        break;
                    default:
                        // 0x0045CD20 is `int3; ret` -- an unknown value type
                        // is a break, not a skip.
                        ::nfs::platform::BreakIntoDebugger();
                        break;
                    }
                }

                ::nfs::Named<CursorReleaseFn>(&::nfs::attrib::CursorRelease)(&into);
            }

            // 0x00677F17 and 0x00677F28, in that order.
            ::nfs::Named<CursorReleaseFn>(&::nfs::attrib::CursorRelease)(&from_lower);
            ::nfs::Named<CursorReleaseFn>(&::nfs::attrib::CursorRelease)(&from_upper);

            if (!::nfs::Named<IterNextFn>(&::nfs::attrib::IterNext)(&iter)) {
                break;
            }
            key = iter.key;  // 0x00677DD7
        }
    }

    // 0x00677F55 and 0x00677F63.
    ::nfs::Named<ReleaseHandleFn>(&::nfs::attrib::HandleRelease)(&lower);
    ::nfs::Named<ReleaseHandleFn>(&::nfs::attrib::HandleRelease)(&upper);
    return self;
}


void CollectionHandle::ScaleUpgradeFactors(
    CollectionHandle* self, EntryCursor& factors) {
    const unsigned count = CursorGetCount(&factors);  // 0x00677B96
    for (unsigned entry = 0; entry < count; ++entry) {
        void* const factor = CursorSlot(&factors, static_cast<int>(entry));
        if (factor == nullptr) {  // 0x00677BCE
            continue;
        }

        const unsigned key =
            *reinterpret_cast<const unsigned*>(
                static_cast<unsigned char*>(factor) + 0x04);
        const float amount =
            *reinterpret_cast<const float*>(
                static_cast<unsigned char*>(factor) + 0x08);

        // 0x00677BE8. How many values the collection already answers with
        // for that key, walking up whatever it inherits from.
        EntryCursor present;
        HandleFindCursor(self, &present, key);
        const unsigned values = CursorGetCount(&present);  // 0x00677BF6
        if (values != 0) {
            // 0x00677C09. Gives the collection a value of its own, so the
            // multiply below does not reach the parent's.
            HandleAddAttribute(self, key, values);

            EntryCursor into;
            HandleFindCursor(self, &into, key);  // 0x00677C16
            const unsigned type = CursorGetTypeKey(&into);  // 0x00677C24

            for (unsigned index = 0; index < values; ++index) {
                switch (type) {  // 0x00677C31
                case kTypeFloat:
                    EntryCursor::ScaleFloat(
                        &into, static_cast<int>(index), amount);
                    break;
                case kTypePair:
                    EntryCursor::ScalePair(
                        &into, static_cast<int>(index), amount);
                    break;
                case kTypeInt:
                    EntryCursor::ScaleInteger(
                        &into, static_cast<int>(index), amount);
                    break;
                default:
                    // An unknown value type is a break, not a skip -- and
                    // the original does not step the index past it either,
                    // because the break falls into the same increment.
                    ::nfs::platform::BreakIntoDebugger();
                    break;
                }
            }

            ::nfs::Named<CursorReleaseFn>(&::nfs::attrib::CursorRelease)(&into);  // 0x00677C89
        }

        ::nfs::Named<CursorReleaseFn>(&::nfs::attrib::CursorRelease)(&present);  // 0x00677C9B
    }
}

CollectionHandle* NFS_THISCALL CollectionHandle::ScaleUpgradeAttributes(
    CollectionHandle* self, CollectionRef* source, CollectionHandle* table,
    unsigned table_key) {
    self->InitializeFromRef(source, 0, nullptr);  // 0x00677B49

    EntryCursor factors;
    CursorInitEmpty(&factors);  // 0x00677B56
    if (HandleTryFindCursor(table, table_key, &factors)) {
        NameUpgradeCollection(self, kScaleName);
        ScaleUpgradeFactors(self, factors);
    }

    ::nfs::Named<CursorReleaseFn>(&::nfs::attrib::CursorRelease)(&factors);  // 0x00677CC0
    return self;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00677ce0, nfs::attrib::CollectionHandle::BlendUpgradeAttributes);
NFS_DIAGNOSTIC_CODE(0x00677ce0, nfs::attrib::CollectionHandle::BlendUpgradeAttributes);
NFS_BIND_CODE(0x00677b20, nfs::attrib::CollectionHandle::ScaleUpgradeAttributes);
NFS_DIAGNOSTIC_CODE(0x00677b20, nfs::attrib::CollectionHandle::ScaleUpgradeAttributes);
