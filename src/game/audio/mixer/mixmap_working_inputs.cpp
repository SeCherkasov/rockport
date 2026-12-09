#include "game/audio/mixer/nfsmixmap.h"
#include "game/audio/legacy/audiomem.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
// Accepted object lookup: thiscall3, RET12; its implementation is unchanged.
void* NFS_THISCALL NFSMixMap_GetObjectPtr(void* self, unsigned key, int wantSecond, int wantDirect);
namespace {
constexpr unsigned kDescription = 0x38;
constexpr unsigned kDynamicMixers = 0x5c;
constexpr unsigned kCurveCount = 0x7c;
constexpr unsigned kScaleCount = 0x80;
constexpr unsigned kInputBlock = 0x128;
constexpr unsigned kScaleInputs = 0x12c;
constexpr unsigned kCurves = 0x130;
constexpr unsigned kEvents = 0x140;
constexpr unsigned kSpatial = 0x14c;
constexpr unsigned kSpatialCount = 0x180;
constexpr unsigned kEventCount = 0x18c;
constexpr unsigned kMasterInputCount = 0x194;
constexpr unsigned kSubInputCount = 0x19c;
constexpr unsigned kMasterInputs = 0x1b0;
constexpr unsigned kSubInputs = 0x1b4;
constexpr unsigned kIdentityMask = 0xe0fffff0u;
constexpr unsigned kClassMask = 0xe0000000u;
constexpr unsigned kElementTable = 0x18;
constexpr unsigned kElementCount = 0x50;
constexpr unsigned kInputBill = 0x3c;
constexpr unsigned kDescriptionGroupCount = 4;
constexpr unsigned kMixerElements = 0x5c;
constexpr unsigned kCurveStride = 0x10;
constexpr unsigned kPointerStride = 4;
constexpr unsigned kLinkedInputStride = 8;
constexpr unsigned kElementIdentity = 8;
constexpr unsigned kSpatialKey = 4;
constexpr unsigned kEventKey = 0x10;

template <class T, class P>
volatile T& Field(P* base, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
unsigned char* Advance(const void* base, unsigned offset) {
    return reinterpret_cast<unsigned char*>(reinterpret_cast<unsigned>(base) + offset);
}
int Signed(unsigned value) { return __builtin_bit_cast(int, value); }
bool IsInputClass(unsigned identity) {
    const unsigned kind = identity & kClassMask;
    return kind == 0x40000000u || kind == 0x60000000u || kind == 0x80000000u;
}
const void* ElementAt(const void* holder, unsigned index) {
    const unsigned slot = index & 0xffu;
    if (holder != nullptr && Signed(slot) < Signed(Field<unsigned>(holder, kElementCount)))
        return Advance(Field<const void*>(holder, kElementTable), slot * kLinkedInputStride);
    return nullptr;
}
unsigned ElementIdentity(const void* element) {
    // The original deliberately dereferences the failed lookup's null result.
    const void* const first = Field<const void*>(::nfs::Opaque(element));
    const void* const second = Field<const void*>(first);
    return Field<unsigned>(second, kElementIdentity) & kIdentityMask;
}

class DistinctInputCounts final {
public:
    explicit DistinctInputCounts(NFSMixMap* self) : self_(self) {}

    unsigned CountCurves() const {
        const int initialCount = Signed(Field<unsigned>(self_, kCurveCount));
        const unsigned char* const base = Field<unsigned char*>(self_, kCurves);
        if (initialCount <= 0) return 0;
        const int count = Signed(Field<unsigned>(self_, kCurveCount));
        unsigned total = 0;
        const unsigned char* cursor = base;
        unsigned index = 0;
        do {
            const unsigned identity = Field<unsigned>(cursor) & kIdentityMask;
            bool fresh = IsInputClass(identity);
            if (fresh) {
                const unsigned char* scan = base;
                for (unsigned previous = 0; Signed(previous) < Signed(index); ++previous) {
                    if ((Field<unsigned>(scan) & kIdentityMask) == identity) fresh = false;
                    scan = Advance(scan, kCurveStride);
                }
            }
            cursor = Advance(cursor, kCurveStride);
            if (fresh) ++total;
            ++index;
        } while (Signed(index) < count);
        return total;
    }

    unsigned CountScaleInputs() {
        scaleCount_ = Signed(Field<unsigned>(self_, kScaleCount));
        if (scaleCount_ <= 0) return 0;
        const int count = Signed(Field<unsigned>(self_, kScaleCount));
        const unsigned* const base = Field<unsigned*>(self_, kScaleInputs);
        unsigned total = 0;
        unsigned index = 0;
        do {
            const unsigned identity = Field<unsigned>(base, index * kPointerStride) & kIdentityMask;
            bool fresh = IsInputClass(identity);
            if (fresh) {
                for (unsigned previous = 0; Signed(previous) < Signed(index); ++previous) {
                    if (identity == (Field<unsigned>(base, previous * kPointerStride) & kIdentityMask)) fresh = false;
                }
            }
            if (fresh) ++total;
            ++index;
        } while (Signed(index) < count);
        return total;
    }

    unsigned CountSpatialInputs() {
        spatialCount_ = Signed(Field<unsigned>(self_, kSpatialCount));
        if (spatialCount_ <= 0) return 0;
        const unsigned char* const base = Advance(Field<unsigned char*>(self_, kSpatial), kPointerStride);
        const unsigned char* entry = base;
        unsigned total = 0;
        for (unsigned index = 0; Signed(index) < spatialCount_; ++index) {
            const unsigned identity = Field<unsigned>(Field<const void*>(entry)) & kIdentityMask;
            bool fresh = true;
            const unsigned char* scan = base;
            for (unsigned previous = 0; Signed(previous) < Signed(index); ++previous) {
                const unsigned other = Field<unsigned>(Field<const void*>(scan)) & kIdentityMask;
                if (identity == other) fresh = false;
                scan = Advance(scan, kLinkedInputStride);
            }
            if (fresh && scaleCount_ > 0) {
                if (MatchesScaleInput(identity)) fresh = false;
            }
            if (fresh) ++total;
            entry = Advance(entry, kLinkedInputStride);
        }
        return total;
    }

    unsigned CountDynamicInputs() const {
        unsigned total = 0;
        const void* const description = Field<const void*>(self_, kDescription);
        const int initialCount = Signed(Field<unsigned>(description, kDescriptionGroupCount));
        if (initialCount <= 0) return total;
        const void* const* cursor = Field<const void* const*>(self_, kDynamicMixers);
        unsigned remaining = Field<unsigned>(description, kDescriptionGroupCount);
        do {
            const void* const item = Field<const void*>(cursor);
            if (item != nullptr) {
                const int entries = Signed(Field<unsigned>(item, kElementCount));
                // The element holder is held across all identities in this mixer.
                const void* const table = entries > 0 ? Field<const void*>(item, kMixerElements) : nullptr;
                for (unsigned index = 0; Signed(index) < entries; ++index) {
                    const unsigned identity = ElementIdentity(ElementAt(table, index));
                    bool fresh = true;
                    for (unsigned previous = 0; Signed(previous) < Signed(index); ++previous) {
                        const unsigned other = ElementIdentity(ElementAt(table, previous));
                        if (other == identity) fresh = false;
                    }
                    if (fresh && scaleCount_ > 0) {
                        if (MatchesScaleInput(identity)) fresh = false;
                    }
                    if (fresh) {
                        const unsigned char* scan = Field<unsigned char*>(self_, kSpatial);
                        if (spatialCount_ > 0) {
                            unsigned left = Field<unsigned>(self_, kSpatialCount);
                            scan = Advance(scan, kPointerStride);
                            do {
                                // This comparison's earlier spatial identity is raw, not masked.
                                if (Field<unsigned>(Field<const void*>(scan)) == identity) fresh = false;
                                scan = Advance(scan, kLinkedInputStride);
                            } while (--left != 0);
                        }
                    }
                    if (fresh) total += Field<unsigned>(Field<const void*>(item, kMixerElements), kInputBill);
                }
            }
            cursor = reinterpret_cast<const void* const*>(Advance(cursor, kPointerStride));
            --remaining;
        } while (remaining != 0);
        return total;
    }

private:
    bool MatchesScaleInput(unsigned identity) const {
        const unsigned char* scan = Field<unsigned char*>(self_, kScaleInputs);
        unsigned left = Field<unsigned>(self_, kScaleCount);
        bool found = false;
        // The earlier held count only gates entry. The fresh count is a DEC/JNE budget.
        do {
            if ((Field<unsigned>(scan) & kIdentityMask) == identity) found = true;
            scan = Advance(scan, kPointerStride);
        } while (--left != 0);
        return found;
    }
    NFSMixMap* const self_;
    int scaleCount_;
    int spatialCount_;
};

class WorkingInputBindings final {
public:
    explicit WorkingInputBindings(NFSMixMap* self) : self_(self) {}

    void ResolveCurves() const {
        const int initialCount = Signed(Field<unsigned>(self_, kCurveCount));
        unsigned char* entry = Field<unsigned char*>(self_, kCurves);
        if (initialCount <= 0) return;
        unsigned index = 0;
        int followingCount;
        do {
            const unsigned key = Field<unsigned>(entry);
            const unsigned answer = Resolve(key, 0, 0);
            Field<unsigned>(entry, 4) = answer;
            followingCount = Signed(Field<unsigned>(self_, kCurveCount));
            entry = Advance(entry, kCurveStride);
            ++index;
        } while (Signed(index) < followingCount);
    }
    void ResolveScaleInputs() const {
        for (unsigned index = 0; Signed(index) < Signed(Field<unsigned>(self_, kScaleCount)); ++index) {
            const unsigned key = Field<unsigned>(Field<unsigned*>(self_, kScaleInputs), index * kPointerStride);
            const unsigned answer = Resolve(key, 0, 0);
            Field<unsigned>(Field<unsigned*>(self_, kScaleInputs), index * kPointerStride) = answer;
        }
    }
    void ResolveSpatialInputs() const {
        const int initialCount = Signed(Field<unsigned>(self_, kSpatialCount));
        unsigned char* slot = Field<unsigned char*>(self_, kSpatial);
        if (initialCount <= 0) return;
        slot = Advance(slot, kPointerStride);
        unsigned index = 0;
        int followingCount;
        do {
            const unsigned key = Field<unsigned>(Field<void*>(slot), kSpatialKey);
            const unsigned answer = Resolve(key, 0, 0);
            Field<unsigned>(Field<void*>(slot), kSpatialKey) = answer;
            followingCount = Signed(Field<unsigned>(self_, kSpatialCount));
            slot = Advance(slot, kLinkedInputStride);
            ++index;
        } while (Signed(index) < followingCount);
    }
    void ResolveEventInputs() const {
        const int initialCount = Signed(Field<unsigned>(self_, kEventCount));
        unsigned char* slot = Field<unsigned char*>(self_, kEvents);
        if (initialCount <= 0) return;
        slot = Advance(slot, kPointerStride);
        unsigned index = 0;
        int followingCount;
        do {
            const unsigned key = Field<unsigned>(Field<void*>(slot), kEventKey);
            const unsigned answer = Resolve(key, 0, 0);
            Field<unsigned>(Field<void*>(slot), kEventKey) = answer;
            followingCount = Signed(Field<unsigned>(self_, kEventCount));
            slot = Advance(slot, kLinkedInputStride);
            ++index;
        } while (Signed(index) < followingCount);
    }
    void ResolveSubInputs() const {
        for (unsigned index = 0; Signed(index) < Signed(Field<unsigned>(self_, kSubInputCount)); ++index) {
            unsigned* const slot = reinterpret_cast<unsigned*>(Advance(Field<unsigned*>(self_, kSubInputs), index * kPointerStride));
            const unsigned answer = Resolve(Field<unsigned>(slot), 1, 0);
            Field<unsigned>(slot) = answer;
        }
    }
    void ResolveMasterInputs() const {
        for (unsigned index = 0; Signed(index) < Signed(Field<unsigned>(self_, kMasterInputCount)); ++index) {
            unsigned* const slot = reinterpret_cast<unsigned*>(Advance(Field<unsigned*>(self_, kMasterInputs), index * kPointerStride));
            const unsigned answer = Resolve(Field<unsigned>(slot), 1, 1);
            Field<unsigned>(slot) = answer;
        }
    }

private:
    unsigned Resolve(unsigned key, int second, int direct) const {
        return reinterpret_cast<unsigned>(NFSMixMap_GetObjectPtr(self_, key, second, direct));
    }
    NFSMixMap* const self_;
};
}  // namespace

void NFS_THISCALL NFSMixMap::AllocateDistinctInputs(NFSMixMap* self) {
    DistinctInputCounts counts(self);
    const unsigned curves = counts.CountCurves();
    const unsigned scales = counts.CountScaleInputs();
    const unsigned spatial = counts.CountSpatialInputs();
    const unsigned dynamic = counts.CountDynamicInputs();
    const unsigned bytes = (dynamic + spatial + scales + curves) << 6;
    void* const block = Alloc(bytes,
        reinterpret_cast<const char*>(NFS_AT(rdata_00899048)), 0);
    Field<void*>(self, kInputBlock) = block;
}

void NFS_THISCALL NFSMixMap::ResolveWorkingInputs(NFSMixMap* self) {
    WorkingInputBindings bindings(self);
    bindings.ResolveCurves();
    bindings.ResolveScaleInputs();
    bindings.ResolveSpatialInputs();
    bindings.ResolveEventInputs();
    bindings.ResolveSubInputs();
    bindings.ResolveMasterInputs();
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004e9420, nfs::audio::NFSMixMap::AllocateDistinctInputs);
NFS_DIAGNOSTIC_CODE(0x004e9420, nfs::audio::NFSMixMap::AllocateDistinctInputs);
NFS_BIND_CODE(0x004e9960, nfs::audio::NFSMixMap::ResolveWorkingInputs);
NFS_DIAGNOSTIC_CODE(0x004e9960, nfs::audio::NFSMixMap::ResolveWorkingInputs);
