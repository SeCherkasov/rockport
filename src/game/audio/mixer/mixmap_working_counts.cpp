#include "game/audio/mixer/nfsmixmap.h"
#include "game/audio/mixer/mixmap_callbacks.h"
#include "game/audio/legacy/audiomem.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::straight {
void NFS_THISCALL NFSMixMap_ResetMapData(void* self);
}

namespace nfs::audio {
namespace {
// Count fields and group offsets proven by the original preparation/allocation bodies.
constexpr unsigned kVoiceCounts = 0x004;
constexpr unsigned kBlob = 0x054;
constexpr unsigned kReferenceMap = 0x038;
constexpr unsigned kDescriptionCount = 0x004;
constexpr unsigned kDescriptionTable = 0x008;
constexpr unsigned kMapStateCount = 0x064;
constexpr unsigned kMixCtlSharedCount = 0x070;
constexpr unsigned kCurveProcCount = 0x07c;
constexpr unsigned kScaleInputCount = 0x080;
constexpr unsigned kCurveBins = 0x088;
constexpr unsigned kSubMixSharedCount = 0x0d8;
constexpr unsigned kMasterMixSharedCount = 0x0dc;
constexpr unsigned kMix3dSharedCount = 0x0e0;
constexpr unsigned kEvtMixSharedCount = 0x0e4;
constexpr unsigned kMixCtlUniqueTotal = 0x178;
constexpr unsigned kMixCtlCount = 0x17c;
constexpr unsigned kMix3dCount = 0x180;
constexpr unsigned kSubMixCount = 0x184;
constexpr unsigned kMasterMixCount = 0x188;
constexpr unsigned kEvtMixCount = 0x18c;
constexpr unsigned kMix3dSubTotal = 0x190;
constexpr unsigned kMasterChannelInputCount = 0x194;
constexpr unsigned kSubChannelInputCount = 0x19c;
constexpr unsigned kMasterChannelOutputCount = 0x1a4;
constexpr unsigned kGroupMixCtl = 0x04;
constexpr unsigned kGroupMix3d = 0x08;
constexpr unsigned kGroupSubMix = 0x0c;
constexpr unsigned kGroupMasterMix = 0x10;
constexpr unsigned kGroupEvtMix = 0x18;

template <class T, class P>
volatile T& Field(P* base, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
unsigned char* Advance(const void* base, unsigned offset) {
    return reinterpret_cast<unsigned char*>(reinterpret_cast<unsigned>(base) + offset);
}
int Signed(unsigned value) { return __builtin_bit_cast(int, value); }

class WorkingCounts final {
public:
    explicit WorkingCounts(NFSMixMap* self) : self_(self),
        blob_(Field<unsigned char*>(self, kBlob)),
        table_(reinterpret_cast<const unsigned*>(Advance(blob_, Field<unsigned>(blob_, kDescriptionTable)))) {}

    void CountGroups() {
        Field<unsigned>(self_, kMapStateCount) = 0;
        for (unsigned group = 0; Signed(group) < Signed(Field<unsigned>(blob_, kDescriptionCount)); ++group) {
            const unsigned offset = Field<unsigned>(table_, group * 4u);
            if (offset == ~0u) continue;
            unsigned char* const record = Advance(blob_, offset);
            const unsigned voiceAt = kVoiceCounts + group * 4u;
            Add(kMapStateCount, Field<unsigned>(self_, voiceAt));
            CountMixControls(record, group, voiceAt);
            CountSpatialMix(record, voiceAt);
            CountEvents(record, group, voiceAt);
            CountSubMix(record, group, voiceAt);
            CountMasterMix(record, group, voiceAt);
        }
    }

    void SumCurveBins() {
        const unsigned first = Field<unsigned>(self_, kCurveBins);
        unsigned total = Field<unsigned>(self_, kCurveProcCount) + first;
        Field<unsigned>(self_, kCurveProcCount) = total;
        for (unsigned bin = 1; bin < 10; ++bin) {
            total += Field<unsigned>(self_, kCurveBins + bin * 8u);
            Field<unsigned>(self_, kCurveProcCount) = total;
        }
    }

private:
    void Add(unsigned offset, unsigned count) {
        Field<unsigned>(self_, offset) = Field<unsigned>(self_, offset) + count;
    }

    unsigned BillChannels(const unsigned char*& cursor, unsigned count, unsigned group) {
        unsigned bill = 0;
        for (unsigned index = 0; index < count; ++index) {
            const unsigned channel = Field<unsigned char>(cursor, 2);
            bill += channel == group ? 1u : Field<unsigned>(self_, kVoiceCounts + channel * 4u);
            cursor = Advance(cursor, 4);
        }
        return bill;
    }

    void CountMixControls(unsigned char* record, unsigned group, unsigned voiceAt) {
        const unsigned offset = Field<unsigned>(record, kGroupMixCtl);
        if (offset == ~0u) return;
        const unsigned bytes = Field<unsigned>(Advance(record, offset)) * 4u;
        void* const seen = Alloc(bytes,
            reinterpret_cast<const char*>(NFS_AT(rdata_00898BA8)), 0);
        // The allocator can replace the block offset and voice count.
        unsigned char* const block = Advance(record, Field<unsigned>(record, kGroupMixCtl));
        const unsigned unique = Field<unsigned>(self_, voiceAt) * Field<unsigned>(block);
        Add(kMixCtlCount, unique);
        const unsigned records = Field<unsigned>(block);
        const unsigned shared = Field<unsigned>(self_, kMixCtlSharedCount);
        const unsigned previousUnique = Field<unsigned>(self_, kMixCtlUniqueTotal);
        Field<unsigned>(self_, kMixCtlSharedCount) = shared + records;
        const unsigned repeated = Field<unsigned>(block, 4) * Field<unsigned>(self_, voiceAt);
        Field<unsigned>(self_, kMixCtlUniqueTotal) = previousUnique + repeated;
        const unsigned char* cursor = Advance(block, 0x10);
        unsigned index = 0;
        int followingCount = Signed(Field<unsigned>(block));
        while (Signed(index) < followingCount) {
            const unsigned word = Field<unsigned>(cursor);
            const unsigned subs = Field<unsigned char>(cursor, 6) & 0xfu;
            const unsigned bin = (word >> 24) & 0xfu;
            Field<unsigned>(seen, index * 4u) = word;
            bool first = true;
            for (unsigned previous = 0; Signed(previous) < Signed(index); ++previous) {
                const unsigned current = Field<unsigned>(cursor);
                if (current == Field<unsigned>(seen, previous * 4u)) first = false;
            }
            if (first) Add(kCurveBins + bin * 8u, Field<unsigned>(self_, voiceAt));
            const unsigned char* sub = Advance(cursor, 8);
            const unsigned bill = BillChannels(sub, subs, group);
            Add(kScaleInputCount, Field<unsigned>(self_, voiceAt) * bill);
            cursor = Advance(cursor, subs * 4u + 8u);
            followingCount = Signed(Field<unsigned>(block));
            ++index;
        }
        Free(seen);
    }

    void CountSpatialMix(unsigned char* record, unsigned voiceAt) {
        const unsigned offset = Field<unsigned>(record, kGroupMix3d);
        if (offset == ~0u) return;
        unsigned char* const block = Advance(record, offset);
        const unsigned masked = Field<unsigned>(block) & 0xffu;
        const unsigned voices = Field<unsigned>(self_, voiceAt);
        const unsigned unique = Field<unsigned>(self_, kMix3dCount);
        Add(kMix3dSharedCount, masked);
        Field<unsigned>(self_, kMix3dCount) = unique + voices * masked;
        const unsigned char* cursor = Advance(block, 0x10);
        unsigned subtotal = 0;
        for (unsigned left = Field<unsigned>(block); Signed(left) > 0; --left) {
            const unsigned subs = Field<unsigned char>(cursor, 3) & 0xfu;
            subtotal += subs;
            cursor = Advance(cursor, subs * 24u);
        }
        Add(kMix3dSubTotal, subtotal);
    }

    void CountEvents(unsigned char* record, unsigned group, unsigned voiceAt) {
        const unsigned offset = Field<unsigned>(record, kGroupEvtMix);
        if (offset == ~0u) return;
        unsigned char* const block = Advance(record, offset);
        const unsigned unique = Field<unsigned>(block) * Field<unsigned>(self_, voiceAt);
        const unsigned previousUnique = Field<unsigned>(self_, kEvtMixCount);
        const unsigned previousShared = Field<unsigned>(self_, kEvtMixSharedCount);
        Field<unsigned>(self_, kEvtMixCount) = previousUnique + unique;
        const unsigned records = Field<unsigned>(block);
        Field<unsigned>(self_, kEvtMixSharedCount) = previousShared + records;
        unsigned bill = 0;
        const unsigned char* cursor = Advance(block, 0x10);
        for (unsigned left = Field<unsigned>(block); Signed(left) > 0; --left) {
            const unsigned subs = Field<unsigned char>(cursor, 6) & 0xfu;
            const unsigned char* sub = Advance(cursor, 0x18);
            bill += BillChannels(sub, subs, group);
            cursor = Advance(cursor, subs * 4u + 0x18u);
        }
        const unsigned voices = Field<unsigned>(self_, voiceAt);
        Add(kScaleInputCount, voices * bill);
    }

    void CountSubMix(unsigned char* record, unsigned group, unsigned voiceAt) {
        const unsigned offset = Field<unsigned>(record, kGroupSubMix);
        if (offset == ~0u) return;
        unsigned char* const block = Advance(record, offset);
        const unsigned records = Field<unsigned>(block);
        const unsigned shared = Field<unsigned>(self_, kSubMixSharedCount);
        const unsigned unique = Field<unsigned>(self_, kSubMixCount);
        Field<unsigned>(self_, kSubMixSharedCount) = shared + records;
        const unsigned repeated = Field<unsigned>(block) * Field<unsigned>(self_, voiceAt);
        Field<unsigned>(self_, kSubMixCount) = unique + repeated;
        const unsigned char* cursor = Advance(block, 0x10);
        unsigned index = 0;
        int followingCount = Signed(Field<unsigned>(block));
        while (Signed(index) < followingCount) {
            const unsigned subs = Field<unsigned char>(cursor, 2);
            cursor = Advance(cursor, 8);
            const unsigned bill = BillChannels(cursor, subs, group);
            Add(kSubChannelInputCount, Field<unsigned>(self_, voiceAt) * bill);
            followingCount = Signed(Field<unsigned>(block));
            ++index;
        }
    }

    void CountMasterMix(unsigned char* record, unsigned group, unsigned voiceAt) {
        const unsigned offset = Field<unsigned>(record, kGroupMasterMix);
        if (offset == ~0u) return;
        unsigned char* const block = Advance(record, offset);
        const unsigned voices = Field<unsigned>(self_, voiceAt);
        const unsigned output = Field<unsigned>(self_, kMasterChannelOutputCount);
        const unsigned shared = Field<unsigned>(self_, kMasterMixSharedCount);
        const unsigned additionalOutput = (voices + 1u) * Field<unsigned>(block, 4);
        const unsigned unique = Field<unsigned>(self_, kMasterMixCount);
        Field<unsigned>(self_, kMasterChannelOutputCount) = output + additionalOutput;
        const unsigned records = Field<unsigned>(block);
        Field<unsigned>(self_, kMasterMixSharedCount) = shared + records;
        const unsigned refreshedVoices = Field<unsigned>(self_, voiceAt);
        const unsigned repeated = refreshedVoices * Field<unsigned>(block);
        Field<unsigned>(self_, kMasterMixCount) = unique + repeated;
        const unsigned char* cursor = Advance(block, 0x10);
        unsigned index = 0;
        int followingCount = Signed(Field<unsigned>(block));
        while (Signed(index) < followingCount) {
            const unsigned subs = Field<unsigned char>(cursor, 2);
            cursor = Advance(cursor, 0xc);
            const unsigned bill = BillChannels(cursor, subs, group);
            Add(kMasterChannelInputCount, Field<unsigned>(self_, voiceAt) * bill);
            followingCount = Signed(Field<unsigned>(block));
            ++index;
        }
    }

    NFSMixMap* const self_;
    unsigned char* const blob_;
    const unsigned* const table_;
};
}  // namespace

void NFS_THISCALL NFSMixMap::RefreshVoiceReferences(NFSMixMap* self) {
    void* const map = Field<void*>(self, kReferenceMap);
    const int initialCount = Signed(Field<unsigned>(map, kDescriptionCount));
    const unsigned* entry = reinterpret_cast<const unsigned*>(Advance(map, Field<unsigned>(map, kDescriptionTable)));
    if (initialCount <= 0) return;
    unsigned index = 0;
    do {
        const unsigned destination = kVoiceCounts + index * 4u;
        Field<unsigned>(self, destination) = 0;
        if (Field<unsigned>(entry) != ~0u) {
            const volatile auto& callbacks = MixMapCallbacks::Slots();
            auto* const callback = callbacks.findVoiceReference;
            Field<unsigned>(self, destination) = reinterpret_cast<unsigned>(callback(index));
        }
        const int followingCount = Signed(Field<unsigned>(Field<void*>(self, kReferenceMap), kDescriptionCount));
        entry = reinterpret_cast<const unsigned*>(Advance(entry, 4));
        ++index;
        if (Signed(index) >= followingCount) break;
    } while (true);
}

void NFS_THISCALL NFSMixMap::CountWorkingBuffers(NFSMixMap* self) {
    // Both description pointers are held before either accepted callback.
    WorkingCounts counts(self);
    ::nfs::straight::NFSMixMap_ResetMapData(self);
    RefreshVoiceReferences(self);
    counts.CountGroups();
    counts.SumCurveBins();
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004e2460, nfs::audio::NFSMixMap::RefreshVoiceReferences);
NFS_DIAGNOSTIC_CODE(0x004e2460, nfs::audio::NFSMixMap::RefreshVoiceReferences);
NFS_BIND_CODE(0x004e24b0, nfs::audio::NFSMixMap::CountWorkingBuffers);
NFS_DIAGNOSTIC_CODE(0x004e24b0, nfs::audio::NFSMixMap::CountWorkingBuffers);
