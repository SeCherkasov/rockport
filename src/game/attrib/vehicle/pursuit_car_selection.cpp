#include "game/ai/ai_asset_names.h"
#include "game/attrib/vehicle/pursuit_car_selection.h"
#include "game/attrib/vehicle/pursuit_car_kind.h"

#include "core/hash.h"
#include "core/hook.h"
#include "game/attrib/instances/default_value.h"
#include "game/sim/random.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {

// Existing pursuit-holder discovery boundary; it does not own the selection.
void* GetGlobalPursuitLevelAttrib();

const char* PursuitCarChoice::Name() const {
    const char* const value = name;
    return value != nullptr ? value : reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
}

bool PursuitCarChoice::IsEligible() const {
    const unsigned hash = HashString_5cc240(Name());
    // Read after hashing, for each candidate in each pass (419B44/419BD6).
    return *reinterpret_cast<const volatile unsigned*>(UnrankedPursuitCarKindAddress()) != hash;
}

unsigned PursuitCarSelection::Count() const {
    return attributes_->cars->Count();
}

const PursuitCarChoice& PursuitCarSelection::RecordAt(unsigned index,
                                                    unsigned byteOffset) const {
    Array* const array = attributes_->cars;
    if (index < array->Count()) {
        return *reinterpret_cast<const PursuitCarChoice*>(
            reinterpret_cast<const unsigned char*>(array) + kArrayHeaderSize + byteOffset);
    }
    return *static_cast<const PursuitCarChoice*>(DefaultValuePtr(sizeof(PursuitCarChoice)));
}

unsigned PursuitCarSelection::EligibleWeight() const {
    unsigned total = 0;
    if (Count() != 0) {
        unsigned index = 0;
        unsigned byteOffset = 0;
        do {
            const PursuitCarChoice& record = RecordAt(index, byteOffset);
            if (record.IsEligible()) {
                // ADD/SUB and the random product wrap as 32-bit words.
                total += static_cast<unsigned>(record.weight);
            }
            ++index;
            byteOffset += sizeof(PursuitCarChoice);
        } while (index < Count());
    }
    return total;
}

const char* PursuitCarSelection::Choose(unsigned remaining) const {
    if (Count() != 0) {
        unsigned index = 0;
        unsigned byteOffset = 0;
        do {
            const PursuitCarChoice& record = RecordAt(index, byteOffset);
            if (record.IsEligible()) {
                remaining -= static_cast<unsigned>(record.weight);
                if (static_cast<int>(remaining) < 0) {
                    // Reload the name after the hash, as at 419C0C.
                    return record.Name();
                }
            }
            byteOffset += sizeof(PursuitCarChoice);
            ++index;
        } while (index < Count());
    }
    return nullptr;
}

const char* PursuitCarSelection::ChooseFromCurrentPursuit() {
    auto* const attributes = static_cast<PursuitCarAttributes*>(GetGlobalPursuitLevelAttrib());
    if (attributes == nullptr) {
        return nullptr;
    }

    const PursuitCarSelection selection(attributes);
    const unsigned total = selection.EligibleWeight();
    // One simulation draw even when no eligible record contributes weight.
    const unsigned draw = sim::SimulationRandom::Shared().Next();
    const int remaining = static_cast<int>(draw * total) >> 16;
    return selection.Choose(static_cast<unsigned>(remaining));
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00419ae0, nfs::attrib::PursuitCarSelection::ChooseFromCurrentPursuit);
NFS_DIAGNOSTIC_CODE(0x00419ae0, nfs::attrib::PursuitCarSelection::ChooseFromCurrentPursuit);

namespace nfs::attrib {
namespace {

unsigned InitializeHelicopterKindHash() {
    const unsigned key = Named<decltype(HashString)>(&HashString)(
        reinterpret_cast<const char*>(NFS_AT(copHelicopterName)));
    *reinterpret_cast<volatile unsigned*>(UnrankedPursuitCarKindAddress()) = key;
    return key;
}

}  // namespace
}  // namespace nfs::attrib

// copheli
NFS_BIND_CODE(0x008847c0, nfs::attrib::InitializeHelicopterKindHash);
NFS_DIAGNOSTIC_CODE(0x008847c0, nfs::attrib::InitializeHelicopterKindHash);
